import Foundation

public struct EnvironmentInfo: Identifiable {
  public let name, source, backend, version, path: String
  public var id: String { path }
}
public enum Inventory {
  public static func scan(
    support: URL = FileManager.default.homeDirectoryForCurrentUser.appendingPathComponent(
      "Library/Application Support"),
    libraries: [URL]? = nil
  ) -> [EnvironmentInfo] {
    let fm = FileManager.default
    func children(_ dir: URL) -> [URL] {
      (try? fm.contentsOfDirectory(
        at: dir, includingPropertiesForKeys: nil, options: .skipsHiddenFiles)) ?? []
    }
    func read(_ url: URL) -> String? {
      guard let attrs = try? fm.attributesOfItem(atPath: url.path),
        attrs[.type] as? FileAttributeType == .typeRegular,
        (attrs[.size] as? Int ?? Int.max) < 1_000_000
      else { return nil }
      return try? String(contentsOf: url, encoding: .utf8)
    }
    func field(_ key: String, _ text: String) -> String? {
      for line in text.split(whereSeparator: \.isNewline) {
        let parts = line.split(separator: "\"", omittingEmptySubsequences: false)
        if parts.count >= 5 && parts[0].trimmingCharacters(in: .whitespaces).isEmpty
          && parts[1] == key
        {
          return String(parts[3])
        }
      }
      return nil
    }
    var result = [EnvironmentInfo]()
    for dir in children(support.appendingPathComponent("CrossOver/Bottles")) {
      guard let cfg = read(dir.appendingPathComponent("cxbottle.conf")) else { continue }
      result.append(
        .init(
          name: dir.lastPathComponent, source: "CrossOver",
          backend: field("CX_GRAPHICS_BACKEND", cfg) ?? "Automatic",
          version: field("Version", cfg) ?? "Unknown", path: dir.resolvingSymlinksInPath().path))
    }
    let roots =
      libraries ?? children(URL(fileURLWithPath: "/Volumes")).map {
        $0.appendingPathComponent("SteamLibrary/steamapps")
      } + [support.appendingPathComponent("Steam/steamapps")]
    for lib in roots {
      for dir in children(lib.appendingPathComponent("compatdata")) {
        let id = dir.lastPathComponent
        guard UInt64(id) != nil, let build = read(dir.appendingPathComponent("notproton-build")),
          let version = build.split(whereSeparator: \.isNewline).first,
          let manifest = read(lib.appendingPathComponent("appmanifest_\(id).acf")),
          let name = field("name", manifest)
        else { continue }
        result.append(
          .init(
            name: name, source: "NotProton", backend: "Unverified", version: String(version),
            path: dir.path))
      }
    }
    return result.sorted { ($0.source, $0.name) < ($1.source, $1.name) }
  }
}
