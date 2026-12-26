import Darwin
import Foundation

// Only this operation can construct a writable installation from the application.
public struct Lab {
  public let root: URL
  public let engine: Engine
  public let payload = Data("MetalScaler disposable test payload v1\n".utf8)
  public init(report: @escaping (String) -> Void) throws {
    let support = try FileManager.default.url(
      for: .applicationSupportDirectory, in: .userDomainMask,
      appropriateFor: nil, create: true)
    try self.init(support: support, report: report)
  }
  init(support: URL, report: @escaping (String) -> Void) throws {
    let data = Data("Original disposable runtime v1\n".utf8)
    let plan = Plan(
      version: "Fixture 1", anchor: "fixture.bin", original: digest(data),
      replacement: digest(payload), adapter: nil)
    root = try prepareLab(support: support, plan: plan, data: data, report: report)
    engine = Engine(root: root, version: plan.version, plan: plan, report: report)
  }
}
