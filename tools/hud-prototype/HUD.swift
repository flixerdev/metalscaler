import AppKit
import QuartzCore

final class HUD: NSView {
    var mode = 1
    var samples = [CGFloat]()
    var start = CACurrentMediaTime()
    var timer: Timer?
    var fps = 58
    let purple = NSColor(srgbRed: 173/255, green: 175/255, blue: 1, alpha: 1)
    let white = NSColor(srgbRed: 244/255, green: 245/255, blue: 250/255, alpha: 1)
    let muted = NSColor(srgbRed: 179/255, green: 183/255, blue: 201/255, alpha: 1)
    override var isFlipped: Bool { true }
    func activate() {
        guard timer == nil else { return }
        timer = Timer.scheduledTimer(withTimeInterval: 1/60, repeats: true) { [weak self] _ in self?.needsDisplay = true }
    }
    func deactivate() { timer?.invalidate(); timer = nil }
    func label(_ s: String, _ x: CGFloat, _ y: CGFloat, _ size: CGFloat, _ color: NSColor, _ bold: Bool = false) {
        (s as NSString).draw(at: NSPoint(x:x,y:y), withAttributes: [.font: NSFont.monospacedDigitSystemFont(ofSize:size,weight:bold ? .semibold : .regular), .foregroundColor:color])
    }
    override func draw(_ dirtyRect: NSRect) {
        NSColor(srgbRed:22/255,green:23/255,blue:30/255,alpha:0.93).setFill()
        NSBezierPath(roundedRect:bounds,xRadius:12,yRadius:12).fill()
        guard let ctx = NSGraphicsContext.current?.cgContext else { return }
        ctx.saveGState(); ctx.translateBy(x:14,y:10); ctx.scaleBy(x:0.24,y:0.24); ctx.translateBy(x:0,y:-14)
        let a = CGMutablePath(); a.move(to:CGPoint(x:0,y:81)); a.addLine(to:CGPoint(x:24.5,y:26.5)); a.addQuadCurve(to:CGPoint(x:36,y:18),control:CGPoint(x:28,y:18)); a.addQuadCurve(to:CGPoint(x:47.5,y:26.5),control:CGPoint(x:44,y:18)); for p in [CGPoint(x:50,y:32.5),CGPoint(x:39.5,y:57.5),CGPoint(x:36,y:49),CGPoint(x:23,y:81)] { a.addLine(to:p) }; a.closeSubpath()
        let b = CGMutablePath(); b.move(to:CGPoint(x:32,y:81)); b.addLine(to:CGPoint(x:56.5,y:26.5)); b.addQuadCurve(to:CGPoint(x:68,y:18),control:CGPoint(x:60,y:18)); b.addQuadCurve(to:CGPoint(x:79.5,y:26.5),control:CGPoint(x:76,y:18)); b.addLine(to:CGPoint(x:81,y:30)); b.addLine(to:CGPoint(x:58,y:81)); b.closeSubpath()
        ctx.setFillColor(white.cgColor); ctx.addPath(a); ctx.addPath(b); ctx.fillPath()
        let c = CGMutablePath(); c.move(to:CGPoint(x:84.5,y:39)); c.addLine(to:CGPoint(x:102,y:81)); c.addLine(to:CGPoint(x:80,y:81)); c.addLine(to:CGPoint(x:73.5,y:64)); c.closeSubpath(); ctx.setFillColor(purple.cgColor); ctx.addPath(c); ctx.fillPath(); ctx.restoreGState()
        label("MetalScaler",46,11,13,white,true)
        purple.setFill(); NSBezierPath(ovalIn:NSRect(x:bounds.width-20,y:17,width:6,height:6)).fill()
        let t = CACurrentMediaTime()-start
        fps = Int((58+2*sin(floor(t*4)/5)).rounded())
        label("\(fps)",14,36,32,white,true); label("FPS",63,51,11,muted)
        label(String(format:"%.1f ms",1000/Double(fps)),bounds.width-73,50,12,purple)
        if mode > 0 {
            let w = bounds.width-28
            let line = CGMutablePath()
            for i in 0...210 {
                let s = t-10+Double(i)/21
                let y = 104+4*sin(s*2.1)+3*sin(s*4.3)-13*pow(max(0,sin(s*0.9)),18)
                let p = CGPoint(x:14+w*CGFloat(i)/210,y:y)
                if i == 0 { line.move(to:p) } else { line.addLine(to:p) }
            }
            let area = line.mutableCopy()!; area.addLine(to:CGPoint(x:14+w,y:125)); area.addLine(to:CGPoint(x:14,y:125)); area.closeSubpath()
            ctx.saveGState(); ctx.addPath(area); ctx.clip()
            if let g = CGGradient(colorsSpace:CGColorSpaceCreateDeviceRGB(),colors:[purple.withAlphaComponent(0.35).cgColor,purple.withAlphaComponent(0).cgColor] as CFArray,locations:[0,1]) { ctx.drawLinearGradient(g,start:CGPoint(x:0,y:85),end:CGPoint(x:0,y:125),options:[]) }; ctx.restoreGState()
            ctx.addPath(line); ctx.setStrokeColor(purple.cgColor); ctx.setLineWidth(1.5); ctx.setLineJoin(.round); ctx.strokePath()
            label("1% LOW",14,132,10,muted); label("SCALER COST",125,132,10,muted)
            label("46 FPS",14,148,14,white,true); label("2.84 ms",125,148,14,white,true)
        }
        let y: CGFloat = mode == 0 ? 82 : 181
        label("MetalFX Temporal",14,y,11,purple,true); label("70%",bounds.width-39,y,11,white)
        if mode > 0 { label("1344 × 756 → 1920 × 1080",14,y+19,11,muted) }
        if mode == 2 { label("History: Valid",14,y+44,11,white); label("Fallback: Inactive",14,y+62,11,white); label("Backend: DXMT",14,y+80,11,white) }
        label("SIMULATED",14,bounds.height-18,9,muted)
    }
}
final class Delegate: NSObject, NSApplicationDelegate {
    var window: NSPanel!
    let hud = HUD()
    var position = 0
    var visible = true
    var generation = 0
    func layout() {
        let size = NSSize(width:hud.mode == 0 ? 180 : 240,height:[120,240,310][hud.mode])
        let r = NSScreen.main!.visibleFrame
        let x = position % 2 == 0 ? r.minX+20 : r.maxX-size.width-20
        let y = position < 2 ? r.maxY-size.height-20 : r.minY+20
        window.setFrame(NSRect(origin:NSPoint(x:x,y:y),size:size),display:true)
        hud.needsDisplay = true
    }
    func toggle() {
        visible.toggle(); generation += 1; let token = generation
        if visible { hud.activate(); window.orderFrontRegardless() }
        NSAnimationContext.runAnimationGroup({ c in c.duration = visible ? 0.16 : 0.12; window.animator().alphaValue = visible ? 1 : 0 },completionHandler:{ [weak self] in guard let self = self, self.generation == token, !self.visible else { return }; self.window.orderOut(nil); self.hud.deactivate() })
    }
    func key(_ e:NSEvent) {
        guard e.modifierFlags.contains([.control,.shift]), !e.isARepeat else { return }
        switch e.keyCode { case 109: toggle(); case 103: hud.mode=(hud.mode+1)%3; layout(); case 111: position=(position+1)%4; layout(); default: break }
    }
    func applicationDidFinishLaunching(_ notification: Notification) {
        window = NSPanel(contentRect:.zero,styleMask:[.borderless,.nonactivatingPanel],backing:.buffered,defer:false)
        window.isOpaque=false; window.backgroundColor = .clear; window.level = .floating; window.hasShadow=false; window.ignoresMouseEvents=true; window.collectionBehavior=[.canJoinAllSpaces,.fullScreenAuxiliary]; window.contentView=hud
        layout(); hud.activate(); window.orderFrontRegardless()
        NSEvent.addGlobalMonitorForEvents(matching:.keyDown) { [weak self] e in self?.key(e) }
        NSEvent.addLocalMonitorForEvents(matching:.keyDown) { [weak self] e in self?.key(e); return e }
    }
}
let app = NSApplication.shared
let delegate = Delegate()
app.delegate = delegate
app.setActivationPolicy(.accessory)
if CommandLine.arguments.contains("--self-test") {
    delegate.applicationDidFinishLaunching(Notification(name: NSApplication.didFinishLaunchingNotification))
    precondition(delegate.window.isVisible && delegate.hud.timer != nil)
    func press(_ code: UInt16) {
        let event = NSEvent.keyEvent(with: .keyDown, location: .zero, modifierFlags: [.control,.shift], timestamp: 0, windowNumber: 0, context: nil, characters: "", charactersIgnoringModifiers: "", isARepeat: false, keyCode: code)!
        delegate.key(event)
    }
    for _ in 0..<3 { press(103) }; precondition(delegate.hud.mode == 1)
    for _ in 0..<4 { press(111) }; precondition(delegate.position == 0)
    press(109); RunLoop.current.run(until: Date().addingTimeInterval(0.5))
    precondition(!delegate.visible && !delegate.window.isVisible && delegate.hud.timer == nil)
    press(109); RunLoop.current.run(until: Date().addingTimeInterval(0.5))
    precondition(delegate.visible && delegate.window.isVisible && delegate.hud.timer != nil)
    print("SELF_TEST_OK: mode, position, hide, show, timer lifecycle")
    delegate.hud.deactivate(); delegate.window.orderOut(nil)
} else { app.run() }
