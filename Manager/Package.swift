// swift-tools-version: 5.9
import PackageDescription
let package = Package(name: "MetalScaler", platforms: [.macOS(.v14)], targets: [
    .target(name: "Deployment"),
    .executableTarget(name: "MetalScaler", dependencies: ["Deployment"]),
    .testTarget(name: "DeploymentTests", dependencies: ["Deployment"])
])
