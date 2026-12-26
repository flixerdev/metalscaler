import AppKit
import Deployment
import SwiftUI

@main
struct MetalScalerApp: App {
  var body: some Scene {
    Window("MetalScaler", id: "manager") {
      Dashboard().frame(minWidth: 840, minHeight: 510)
    }.defaultSize(width: 940, height: 590)
  }
}

struct Dashboard: View {
  @State private var inventory = [EnvironmentInfo]()
  @State private var selection: String?
  @State private var lab: Lab?
  @State private var status: Status?
  @State private var log = [String]()
  @State private var error: String?
  @State private var busy = false
  private var testing: Bool { selection == "lab" }
  private var selected: EnvironmentInfo? { inventory.first { $0.id == selection } }
  private var detail: String {
    if testing {
      return lab?.root.path
        ?? "Open the private test folder to install, restore or recover a test payload."
    }
    return selected?.path ?? "Choose a detected environment or the deployment test."
  }
  private func scan() async {
    busy = true
    let result = await Task.detached { Inventory.scan() }.value
    inventory = result
    if !testing && selected == nil { selection = result.first?.id ?? "lab" }
    busy = false
  }
  private func run(_ action: (Lab) throws -> Void) {
    do {
      error = nil
      if lab == nil { lab = try Lab { message in log.append(message) } }
      guard let lab else { return }
      try action(lab)
      status = try lab.engine.status()
      log.append("Verified SHA-256 • \(status!.rawValue)")
    } catch {
      self.error = error.localizedDescription
      status = nil
    }
  }
  private func export() {
    let panel = NSSavePanel()
    panel.nameFieldStringValue = "MetalScaler-diagnostics.txt"
    let lines =
      inventory.map { "\($0.source) • \($0.name) • \($0.backend) • \($0.version)" } + log + [
        error ?? ""
      ]
    if panel.runModal() == .OK, let url = panel.url {
      do {
        try lines.joined(separator: "\n").write(to: url, atomically: true, encoding: .utf8)
      } catch { self.error = error.localizedDescription }
    }
  }
  var body: some View {
    NavigationSplitView {
      List(selection: $selection) {
        ForEach(["CrossOver", "NotProton"], id: \.self) { source in
          Section(source) {
            ForEach(inventory.filter { $0.source == source }) { item in
              Label(
                item.name, systemImage: source == "CrossOver" ? "shippingbox" : "gamecontroller"
              )
              .lineLimit(2).tag(item.id)
            }
          }
        }
        Section("Tools") { Label("Deployment test", systemImage: "testtube.2").tag("lab") }
      }.navigationSplitViewColumnWidth(min: 210, ideal: 240, max: 340)
    } detail: {
      VStack(alignment: .leading, spacing: 16) {
        HStack {
          Text(testing ? "Deployment test" : selected?.name ?? "Environments").font(.title.bold())
          Spacer()
          if busy { ProgressView().controlSize(.small) }
        }
        Text(detail).font(.callout).foregroundStyle(.secondary).textSelection(.enabled).lineLimit(3)
        Form {
          LabeledContent(
            "Environment", value: testing ? "Disposable local files" : selected?.source ?? "—")
          LabeledContent("Runtime version", value: testing ? "Fixture 1" : selected?.version ?? "—")
          LabeledContent(
            "Configured backend", value: testing ? "None" : selected?.backend.uppercased() ?? "—")
          LabeledContent(
            "MetalScaler",
            value: testing ? status?.rawValue.capitalized ?? "Unchecked" : "Unverified • Read only")
          LabeledContent("Providers", value: testing ? "Test payload only" : "No validated package")
        }.formStyle(.grouped).frame(minHeight: 210, maxHeight: 240)
        if testing {
          Text(
            "This test changes only fixture.bin in a private test folder. No game files are used."
          ).foregroundStyle(.secondary)
        } else {
          Label(
            "Installation is disabled until a package is verified for this environment.",
            systemImage: "lock")
        }
        HStack {
          if testing && lab == nil {
            Button("Open Test Folder") { run { _ in } }.buttonStyle(.borderedProminent)
          } else {
            Button("Install MetalScaler") { run { try $0.engine.install($0.payload) } }
              .buttonStyle(.borderedProminent).disabled(!testing || status != .original)
            Button("Restore Original Runtime") { run { try $0.engine.restore() } }
              .disabled(!testing || status != .installed)
            Button("Validate & Recover") { run { try $0.engine.recover() } }.disabled(!testing)
          }
        }
        if let error {
          Text(error).foregroundStyle(.red).textSelection(.enabled)
        } else if testing, let last = log.last {
          Label(last, systemImage: "checkmark.circle").foregroundStyle(.green)
        }
        Spacer()
        Divider()
        HStack {
          Text("\(inventory.count) environments").foregroundStyle(.secondary)
          Spacer()
          Button("Export Diagnostics…", action: export)
          Button("Refresh") { Task { await scan() } }.disabled(busy)
        }
      }.padding(24)
    }.task { await scan() }
  }
}
