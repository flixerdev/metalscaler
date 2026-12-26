import CryptoKit
import Darwin
import Foundation

public func digest(_ data: Data) -> String {
  SHA256.hash(data: data).map { String(format: "%02x", $0) }.joined()
}

// A trusted, compiled-in recipe. Never derive expected digests from an installation.
public struct Plan: Codable, Equatable {
  let version, anchor, original, replacement: String
  var adapter: String?
  var target: String { adapter ?? anchor }
}
public enum Status: String { case original, installed, interrupted }
enum Stage { case prepared, replaced, failedCheck }
struct Failure: LocalizedError {
  let message: String
  init(_ message: String) { self.message = message }
  var errorDescription: String? { message }
}
private func require(_ valid: Bool, _ why: String) throws {
  if !valid { throw Failure(why) }
}
private func check(_ result: Int32, _ name: String) throws {
  if result < 0 { throw Failure("\(name) — \(String(cString: strerror(errno)))") }
}

// All target operations are relative to one locked, non-shared directory.
// No recursive paths, followed links, or writes through existing file handles.
private struct Folder {
  let fd: Int32
  let report: (String) -> Void
  func read(_ name: String) throws -> Data? {
    let f = openat(fd, name, O_RDONLY | O_NOFOLLOW | O_NONBLOCK)
    if f == -1 && errno == ENOENT { return nil }
    try check(f, name)
    defer { close(f) }
    var s = stat()
    try check(fstat(f, &s), name)
    try require(
      s.st_mode & S_IFMT == S_IFREG && s.st_nlink == 1 && s.st_uid == geteuid()
        && s.st_size <= 128 * 1024 * 1024, "Refusing shared or unsafe file \(name)")
    return try FileHandle(fileDescriptor: f, closeOnDealloc: false).readToEnd() ?? Data()
  }
  func hash(_ name: String) throws -> String? { try read(name).map(digest) }
  func move(_ from: String, _ to: String, swap: Bool = false) throws {
    try check(renameatx_np(fd, from, fd, to, UInt32(swap ? RENAME_SWAP : RENAME_EXCL)), to)
    report("\(swap ? "Exchanged" : "Moved") \(from) → \(to)")
    try check(fsync(fd), "Sync directory")
  }
  func remove(_ name: String) throws {
    try check(unlinkat(fd, name, 0), name)
    report("Removed \(name)")
    try check(fsync(fd), "Sync directory")
  }
  func permissions(_ name: String) throws -> mode_t {
    var s = stat()
    try check(fstatat(fd, name, &s, AT_SYMLINK_NOFOLLOW), name)
    try require(
      s.st_mode & S_IFMT == S_IFREG && s.st_mode & 0o7022 == 0,
      "Refusing special or shared permissions")
    return s.st_mode & 0o777
  }
  func create(_ data: Data, _ name: String, mode: mode_t = 0o600) throws {
    let temp = ".ms-" + UUID().uuidString
    let f = openat(fd, temp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0o600)
    try check(f, name)
    defer { close(f) }
    do {
      try FileHandle(fileDescriptor: f, closeOnDealloc: false).write(contentsOf: data)
      try check(fchmod(f, mode), name)
      try check(fsync(f), name)
      try require(try read(temp) == data, "Verification failed for \(name)")
      try move(temp, name)
    } catch {
      if unlinkat(fd, temp, 0) == 0 { report("Removed staging file \(temp)") }
      throw error
    }
  }
}

public struct Engine {
  let root: URL
  let version: String
  let plan: Plan
  var report: (String) -> Void = { _ in }
  private let pending = ".ms-pending", live = ".ms-installed"
  private let backup = ".ms-backup", stage = ".ms-stage"
  init(root: URL, version: String, plan: Plan, report: @escaping (String) -> Void = { _ in }) {
    self.root = root
    self.version = version
    self.plan = plan
    self.report = report
  }
  private func locked<T>(_ action: (Folder) throws -> T) throws -> T {
    try require(
      version == plan.version && !version.isEmpty && plan.original != plan.replacement,
      "Unsupported runtime or package identity")
    for name in [plan.anchor, plan.target] {
      try require(
        name.range(of: #"^[a-zA-Z0-9][a-zA-Z0-9._-]{0,100}\z"#, options: .regularExpression) != nil,
        "Unsafe file name")
    }
    try require(
      root.isFileURL && !root.pathComponents.contains("..")
        && root.path != "/" && plan.adapter?.lowercased() != plan.anchor.lowercased(),
      "Select a canonical, private deployment folder")
    let fd = open(root.path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW_ANY)
    try check(fd, root.path)
    defer { close(fd) }
    var s = stat()
    try check(fstat(fd, &s), "Directory")
    try require(s.st_uid == geteuid() && s.st_mode & 0o022 == 0, "Refusing shared directory")
    try require(flock(fd, LOCK_EX | LOCK_NB) == 0, "Another operation is in progress")
    return try action(Folder(fd: fd, report: report))
  }
  private func inspect(_ d: Folder) throws -> Status {
    let active = try d.read(live)
    let intent = try d.read(pending)
    let current = try d.hash(plan.target)
    let saved = try d.hash(backup)
    let staged = try d.hash(stage)
    if plan.adapter != nil {
      try require(
        try d.hash(plan.anchor) == plan.original && saved == nil,
        "Runtime changed or backup conflict")
    }
    let initial: String? = plan.adapter == nil ? plan.original : nil
    guard let manifest = active ?? intent else {
      try require(
        current == initial && saved == nil && staged == nil,
        "Unknown files or missing runtime. No changes made.")
      return .original
    }
    try require(
      (active == nil || intent == nil)
        && (try JSONDecoder().decode(Plan.self, from: manifest)) == plan,
      "Manifest conflict. Preserve files for inspection.")
    try require(
      saved == nil || saved == initial
        || (intent != nil && plan.adapter == nil && current == initial
          && saved == plan.replacement),
      "Backup checksum mismatch")
    if active != nil {
      try require(
        saved == initial && current == plan.replacement && staged == nil,
        "Runtime or backup changed. Restore blocked.")
      return .installed
    }
    try require(
      (current == initial || (current == plan.replacement && saved == initial))
        && (staged == nil || staged == initial || staged == plan.replacement),
      "Unsafe recovery state")
    return .interrupted
  }
  public func status() throws -> Status { try locked(inspect) }
  public func install(_ bytes: Data) throws { try install(bytes, interrupt: nil) }
  func install(_ bytes: Data, interrupt: Stage?) throws {
    try locked { d in
      try require(digest(bytes) == plan.replacement, "Package checksum mismatch")
      switch try inspect(d) {
      case .installed: return
      case .interrupted: throw Failure("Run recovery first")
      case .original: break
      }
      try d.create(JSONEncoder().encode(plan), pending)
      do {
        let mode: mode_t = plan.adapter == nil ? try d.permissions(plan.anchor) : 0o600
        if plan.adapter == nil {
          guard let prior = try d.read(plan.anchor), digest(prior) == plan.original else {
            throw Failure("Runtime changed")
          }
          try d.create(prior, backup, mode: mode)
        }
        try d.create(bytes, stage, mode: mode)
        if interrupt == .prepared { throw Failure("Interrupted") }
        _ = try inspect(d)
        try d.move(stage, plan.target, swap: plan.adapter == nil)
        if plan.adapter == nil {
          guard try d.hash(stage) == plan.original else {
            try d.move(stage, plan.target, swap: true)
            throw Failure("Concurrent runtime update")
          }
          try d.remove(stage)
        }
        if interrupt == .replaced { throw Failure("Interrupted") }
        try require(
          try d.hash(plan.target) == plan.replacement && interrupt != .failedCheck,
          "Post-install check failed")
        try d.move(pending, live)
      } catch {
        if interrupt == nil || interrupt == .failedCheck { try rollback(d) }
        throw error
      }
    }
  }
  private func rollback(_ d: Folder, interrupt: Stage? = nil) throws {
    try require(try inspect(d) == .interrupted, "Missing recovery intent")
    if try d.read(stage) != nil { try d.remove(stage) }
    if try d.hash(plan.target) == plan.replacement {
      if plan.adapter == nil {
        try d.move(backup, plan.target, swap: true)
        guard try d.hash(backup) == plan.replacement else {
          try d.move(backup, plan.target, swap: true)
          throw Failure("Concurrent update")
        }
        try d.remove(backup)
      } else {
        try d.remove(plan.target)
      }
    }
    if interrupt == .replaced { throw Failure("Interrupted") }
    try require(try d.hash(plan.anchor) == plan.original, "Restore verification failed")
    if let h = try d.hash(backup), h == plan.original || h == plan.replacement {
      try d.remove(backup)
    }
    try d.remove(pending)
  }
  public func recover() throws {
    try locked { d in if try inspect(d) == .interrupted { try rollback(d) } }
  }
  public func restore() throws { try restore(interrupt: nil) }
  func restore(interrupt: Stage?) throws {
    try locked { d in
      switch try inspect(d) {
      case .original: return
      case .installed: try d.move(live, pending)
      case .interrupted: break
      }
      try rollback(d, interrupt: interrupt)
    }
  }
}

// A stable, private location allows interrupted transactions to be reopened.
// Initialize only a new directory. A missing file in an old lab is a conflict.
func prepareLab(support: URL, plan: Plan, data: Data, report: @escaping (String) -> Void) throws
  -> URL
{
  var fd = open(support.path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW_ANY)
  try check(fd, "Application Support")
  defer { close(fd) }
  var url = support
  var fresh = false
  for part in ["MetalScaler", "DeploymentTests", "Fixture-v1"] {
    url.appendPathComponent(part, isDirectory: true)
    fresh = mkdirat(fd, part, 0o700) == 0
    if !fresh && errno != EEXIST { throw Failure("Cannot create \(part)") }
    let child = openat(fd, part, O_RDONLY | O_DIRECTORY | O_NOFOLLOW)
    try check(child, part)
    close(fd)
    fd = child
    var info = stat()
    try check(fstat(fd, &info), part)
    try require(info.st_uid == geteuid() && info.st_mode & 0o022 == 0, "Unsafe test folder")
  }
  if fresh {
    try check(flock(fd, LOCK_EX | LOCK_NB), "Fixture lock")
    try Folder(fd: fd, report: report).create(data, plan.anchor)
  }
  return url
}
