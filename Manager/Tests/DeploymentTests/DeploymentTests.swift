import XCTest

@testable import Deployment

final class DeploymentTests: XCTestCase {
  let fm = FileManager.default
  let original = Data("runtime".utf8), patch = Data("candidate".utf8)
  var root: URL!
  var target: URL { root.appendingPathComponent("runtime.bin") }
  var backup: URL { root.appendingPathComponent(".ms-backup") }
  var plan: Plan {
    Plan(
      version: "1", anchor: "runtime.bin", original: digest(original),
      replacement: digest(patch), adapter: nil)
  }
  var engine: Engine { Engine(root: root, version: "1", plan: plan) }
  override func setUpWithError() throws {
    let physical = try XCTUnwrap(realpath(fm.temporaryDirectory.path, nil))
    defer { free(physical) }
    root = URL(fileURLWithPath: String(cString: physical)).appendingPathComponent(UUID().uuidString)
    try fm.createDirectory(at: root, withIntermediateDirectories: false)
    try original.write(to: target)
  }
  override func tearDownWithError() throws {
    chmod(root.path, 0o700)
    try fm.removeItem(at: root)
  }
  func testRoundTrip() throws {
    for _ in 0..<2 {
      try engine.install(patch)
      try engine.install(patch)
      XCTAssertEqual(try Data(contentsOf: backup), original)
      XCTAssertEqual(try Data(contentsOf: target), patch)
      XCTAssertEqual(try engine.status(), .installed)
      try engine.restore()
      XCTAssertEqual(digest(try Data(contentsOf: target)), plan.original)
      XCTAssertEqual(try engine.status(), .original)
    }
  }
  func testInterruptions() throws {
    for stage in [Stage.prepared, .replaced] {
      XCTAssertThrowsError(try engine.install(patch, interrupt: stage))
      try engine.recover()
      XCTAssertEqual(try engine.status(), .original)
      XCTAssertEqual(try Data(contentsOf: target), original)
    }
    try engine.install(patch)
    XCTAssertThrowsError(try engine.restore(interrupt: .replaced))
    try engine.recover()
    XCTAssertEqual(try engine.status(), .original)
  }
  func testRollback() throws {
    XCTAssertThrowsError(try engine.install(patch, interrupt: .failedCheck))
    XCTAssertEqual(try engine.status(), .original)
  }
  func testCorruptionAndUpdate() throws {
    try engine.install(patch)
    try patch.write(to: backup)
    XCTAssertThrowsError(try engine.restore())
    XCTAssertEqual(try Data(contentsOf: target), patch)
    try original.write(to: backup)
    try Data("new".utf8).write(to: target)
    XCTAssertThrowsError(try engine.restore())
    XCTAssertThrowsError(try engine.recover())
    XCTAssertEqual(try Data(contentsOf: target), Data("new".utf8))
  }
  func testIdentity() throws {
    XCTAssertThrowsError(try Engine(root: root, version: "2", plan: plan).install(patch))
    XCTAssertThrowsError(try engine.install(original))
    try fm.removeItem(at: target)
    XCTAssertThrowsError(try engine.install(patch))
    try patch.write(to: target)
    XCTAssertThrowsError(try engine.install(patch))
  }
  func testLinksAndLock() throws {
    let other = root.appendingPathComponent("other")
    try fm.linkItem(at: target, to: other)
    XCTAssertThrowsError(try engine.install(patch))
    try fm.removeItem(at: target)
    try fm.createSymbolicLink(at: target, withDestinationURL: other)
    XCTAssertThrowsError(try engine.install(patch))
    try fm.removeItem(at: target)
    try fm.moveItem(at: other, to: target)
    try fm.createSymbolicLink(at: other, withDestinationURL: root)
    XCTAssertThrowsError(try Engine(root: other, version: "1", plan: plan).install(patch))
    let fd = open(root.path, O_RDONLY)
    defer { close(fd) }
    XCTAssertEqual(flock(fd, LOCK_EX | LOCK_NB), 0)
    XCTAssertThrowsError(try engine.install(patch))
  }
  func testPermissions() throws {
    XCTAssertEqual(chmod(root.path, 0o500), 0)
    XCTAssertThrowsError(try engine.install(patch))
  }
  func testAdapter() throws {
    var config = plan
    config.adapter = "adapter.dll"
    let e = Engine(root: root, version: "1", plan: config)
    let url = root.appendingPathComponent("adapter.dll")
    try patch.write(to: url)
    XCTAssertThrowsError(try e.install(patch))
    try fm.removeItem(at: url)
    try e.install(patch)
    XCTAssertEqual(try Data(contentsOf: target), original)
    try Data("updated".utf8).write(to: target)
    XCTAssertThrowsError(try e.restore())
    try original.write(to: target)
    try e.restore()
    XCTAssertFalse(fm.fileExists(atPath: url.path))
    config.adapter = "../escape"
    XCTAssertThrowsError(try Engine(root: root, version: "1", plan: config).install(patch))
  }
  func testCrashAfterRestoreExchange() throws {
    try engine.install(patch)
    try fm.moveItem(
      at: root.appendingPathComponent(".ms-installed"),
      to: root.appendingPathComponent(".ms-pending"))
    XCTAssertEqual(renamex_np(backup.path, target.path, UInt32(RENAME_SWAP)), 0)
    try engine.recover()
    XCTAssertEqual(try engine.status(), .original)
  }
  func testDiscovery() throws {
    let config = root.appendingPathComponent("CrossOver/Bottles/Trial/cxbottle.conf")
    try fm.createDirectory(
      at: config.deletingLastPathComponent(), withIntermediateDirectories: true)
    try Data(#""CX_GRAPHICS_BACKEND" = "dxmt""#.utf8).write(to: config)
    let found = Inventory.scan(support: root, libraries: [])
    XCTAssertEqual(found.map(\.name), ["Trial"])
    XCTAssertEqual(found.first?.backend, "dxmt")
  }

  func testExecutableMode() throws {
    XCTAssertEqual(chmod(target.path, 0o755), 0)
    try engine.install(patch)
    XCTAssertTrue(fm.isExecutableFile(atPath: target.path))
    try engine.restore()
    XCTAssertEqual(try fm.attributesOfItem(atPath: target.path)[.posixPermissions] as? Int, 0o755)
  }
  func testPrivateRuntimeCopy() throws {
    guard let stock = ProcessInfo.processInfo.environment["MS_STOCK"],
      let candidate = ProcessInfo.processInfo.environment["MS_CANDIDATE"]
    else {
      throw XCTSkip("Set MS_STOCK and MS_CANDIDATE for the private DXMT fixture")
    }
    let config = Plan(
      version: "27.0.0.41428", anchor: "winemetal.so",
      original: "d0dd5a9052bb019c4c70b717f4ced6f87682bd51dc1d1476c4c3f5f7d7c5055a",
      replacement: "0aa573cd56a786656642991b0bdca16a6ad302a82d3ec163711a81732d33614e", adapter: nil)
    let dest = root.appendingPathComponent(config.anchor)
    try fm.copyItem(at: URL(fileURLWithPath: stock), to: dest)
    let e = Engine(root: root, version: config.version, plan: config)
    try e.install(Data(contentsOf: URL(fileURLWithPath: candidate)))
    XCTAssertEqual(digest(try Data(contentsOf: dest)), config.replacement)
    try e.restore()
    XCTAssertTrue(fm.isExecutableFile(atPath: dest.path))
    XCTAssertEqual(digest(try Data(contentsOf: dest)), config.original)
  }

  func testReopenInterruptedLab() throws {
    let first = try Lab(support: root, report: { _ in })
    XCTAssertThrowsError(try first.engine.install(first.payload, interrupt: .replaced))
    let next = try Lab(support: root, report: { _ in })
    XCTAssertEqual(first.root, next.root)
    XCTAssertEqual(try next.engine.status(), .interrupted)
    try next.engine.recover()
    XCTAssertEqual(try next.engine.status(), .original)
  }
  func testRefuseRedirectedLab() throws {
    let dir = root.appendingPathComponent("MetalScaler")
    let foreign = root.appendingPathComponent("foreign")
    try fm.createDirectory(at: foreign, withIntermediateDirectories: false)
    try fm.createSymbolicLink(at: dir, withDestinationURL: foreign)
    XCTAssertThrowsError(try Lab(support: root, report: { _ in }))
    XCTAssertEqual(try fm.contentsOfDirectory(atPath: foreign.path), [])
  }
}
