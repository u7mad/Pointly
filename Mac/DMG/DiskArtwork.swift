// Run with xcrun swift Mac/DMG/DiskArtwork.swift <output directory>.
// Finder draws the live application, alias and both localized labels.
import AppKit

let output = URL(fileURLWithPath: CommandLine.arguments[1], isDirectory: true)
try FileManager.default.createDirectory(at: output, withIntermediateDirectories: true)
// Allow room for Finder tabs, the path bar and status bar.
let width = 680, height = 492
let space = CGColorSpace(name: CGColorSpace.sRGB)!

func color(_ rgb: Int, _ alpha: CGFloat = 1) -> NSColor {
    NSColor(srgbRed: CGFloat(rgb >> 16) / 255, green: CGFloat((rgb >> 8) & 255) / 255,
            blue: CGFloat(rgb & 255) / 255, alpha: alpha)
}

func paint(_ c: CGContext) {
    typealias P = CGPoint
    func gradient(_ colors: [NSColor]) -> CGGradient {
        CGGradient(colorsSpace: space, colors: colors.map { $0.cgColor } as CFArray, locations: nil)!
    }
    func wash(_ start: P, _ end: P, _ colors: [NSColor]) {
        c.drawLinearGradient(gradient(colors), start: start, end: end,
                             options: [.drawsBeforeStartLocation, .drawsAfterEndLocation])
    }
    func glow(_ x: CGFloat, _ y: CGFloat, _ radius: CGFloat, _ rgb: Int, _ opacity: CGFloat) {
        let center = P(x: x, y: y)
        let shades = [opacity, opacity * 0.32, 0].map { color(rgb, $0) }
        c.drawRadialGradient(gradient(shades), startCenter: center, startRadius: 0,
                             endCenter: center, endRadius: radius, options: [])
    }
    func dot(_ x: CGFloat, _ y: CGFloat, _ r: CGFloat, _ ink: NSColor) {
        c.setFillColor(ink.cgColor)
        c.fillEllipse(in: CGRect(x: x - r, y: y - r, width: 2 * r, height: 2 * r))
    }
    func sparkle(_ x: CGFloat, _ y: CGFloat, _ radius: CGFloat, gold: Bool = false) {
        glow(x, y, radius * 3.5, gold ? 0xffb547 : 0x48ffde, 0.16)
        c.saveGState()
        c.translateBy(x: x, y: y)
        c.scaleBy(x: radius, y: radius)
        c.move(to: P(x: -0.085, y: -0.90))
        for _ in 0..<4 {
            c.addCurve(to: P(x: 0.085, y: -0.9), control1: P(x: -0.06, y: -1.035),
                       control2: P(x: 0.06, y: -1.035))
            c.addCurve(to: P(x: 0.9, y: -0.085), control1: P(x: 0.187, y: -0.333),
                       control2: P(x: 0.333, y: -0.187))
            c.rotate(by: .pi / 2)
        }
        c.closePath()
        c.clip()
        wash(P(x: 0, y: -1), P(x: 0, y: 1), gold
             ? [color(0xfff8c6), color(0xffd663), color(0xffa134)]
             : [color(0xdcfff8), color(0x42dfcc)])
        c.restoreGState()
    }
    func label(_ text: String, y: CGFloat, size: CGFloat, weight: NSFont.Weight, ink: Int) {
        let font = NSFont.systemFont(ofSize: size, weight: weight)
        let rounded = NSFont(descriptor: font.fontDescriptor.withDesign(.rounded)!, size: size)!
        let attrs: [NSAttributedString.Key: Any] = [.font: rounded, .foregroundColor: color(ink)]
        let extent = text.size(withAttributes: attrs)
        text.draw(at: P(x: round((CGFloat(width) - extent.width) / 2), y: round(y - extent.height / 2)),
                  withAttributes: attrs)
    }

    wash(.zero, P(x: 90, y: 420), [color(0x182740), color(0x111e34), color(0x0b1426)])
    glow(664, -38, 291, 0x00b3b9, 0.35)
    glow(24, 470, 252, 0x1cbbbc, 0.30)
    glow(340, 282, 326, 0x214a77, 0.23)

    // Carry the orbit from the Pointly icon through the corners.
    for turn in 0...1 {
        c.saveGState()
        if turn == 1 {
            c.translateBy(x: 680, y: 451)
            c.scaleBy(x: -1, y: -1)
        }
        for i in 0...6 {
            let offset = CGFloat(i) * 11
            c.move(to: P(x: 377 + offset * 2, y: -24))
            c.addCurve(to: P(x: 733, y: 188 - offset), control1: P(x: 645 + offset, y: -8),
                       control2: P(x: 587 + offset, y: 129 - offset))
            c.setLineWidth(i == 2 ? 1.6 : 0.65)
            c.setStrokeColor(color(0x6bffec, i == 2 ? 0.43 : 0.18).cgColor)
            c.strokePath()
        }
        glow(611, 66, 38, 0x60fff5, 0.20)
        sparkle(611, 66, 7)
        c.restoreGState()
    }

    for (x, y) in [(50, 49), (92, 116), (48, 228), (199, 69), (243, 141), (398, 304),
                   (141, 357), (234, 408), (601, 417), (457, 386), (624, 273), (558, 329), (471, 38), (582, 102), (296, 324)] {
        dot(CGFloat(x), CGFloat(y), 1.3, color(0xa9dfee, 0.52))
    }
    sparkle(110, 66, 4)
    sparkle(592, 316, 5, gold: true)
    sparkle(419, 42, 10, gold: true)
    label("Pointly", y: 61, size: 42, weight: .bold, ink: 0xf4fcff)
    label("Drag Pointly to Applications to install.", y: 106, size: 17, weight: .medium, ink: 0xc3d9e6)

    // The two icon centers match the positions stored in the disk's .DS_Store.
    for x: CGFloat in [175, 505] {
        glow(x, 215, 117, 0x35e5cb, 0.18)
        let well = CGRect(x: x - 60, y: 155, width: 120, height: 120)
        let path = CGPath(roundedRect: well, cornerWidth: 32, cornerHeight: 32, transform: nil)
        c.addPath(path)
        c.setFillColor(color(0xd9ffff, 0.053).cgColor)
        c.setStrokeColor(color(0xa4fff0, 0.21).cgColor)
        c.setLineWidth(1)
        c.drawPath(using: .fillStroke)

        // Finder renders dark filenames on a picture background.
        let plate = CGRect(x: x - 69, y: 271, width: 138, height: 27)
        c.saveGState()
        c.addPath(CGPath(roundedRect: plate, cornerWidth: 13.5, cornerHeight: 13.5, transform: nil))
        c.clip()
        wash(P(x: x, y: 271), P(x: x, y: 298), [color(0xc7f9f1), color(0x8ddfcf)])
        c.restoreGState()
    }
    glow(348, 204, 65, 0x18b8c5, 0.15)
    for i in 0...2 {
        let n = CGFloat(i)
        dot(266 + n * 10, 222 - 4.5 * n, 1.5 + n * 0.3, color(0x50ecd6, 0.35 + 0.17 * n))
    }
    c.saveGState()
    c.move(to: P(x: 296, y: 209))
    c.addCurve(to: P(x: 412, y: 220), control1: P(x: 339, y: 192), control2: P(x: 381, y: 200))
    c.move(to: P(x: 406, y: 199))
    c.addLine(to: P(x: 412, y: 220))
    c.addLine(to: P(x: 391, y: 225))
    c.setLineCap(.round)
    c.setLineJoin(.round)
    c.setLineWidth(5)
    c.replacePathWithStrokedPath()
    c.clip()
    wash(P(x: 292, y: 206), P(x: 410, y: 206), [color(0x39cbcb), color(0x62f9dd), color(0xbaffed)])
    c.restoreGState()

    label("made by a7mad", y: 341, size: 13, weight: .medium, ink: 0x91b2c6)
    for x: CGFloat in [244, 410] {
        c.setFillColor(color(0x91b2c6, 0.36).cgColor)
        c.fill(CGRect(x: x, y: 341, width: 26, height: 1))
    }
}

for scale in [1, 2] {
    let image = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: width * scale,
        pixelsHigh: height * scale, bitsPerSample: 8, samplesPerPixel: 4, hasAlpha: true,
        isPlanar: false, colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
    let c = NSGraphicsContext(bitmapImageRep: image)!.cgContext
    NSGraphicsContext.saveGraphicsState()
    NSGraphicsContext.current = NSGraphicsContext(cgContext: c, flipped: true)
    c.translateBy(x: 0, y: CGFloat(height * scale))
    c.scaleBy(x: CGFloat(scale), y: -CGFloat(scale))
    paint(c)
    NSGraphicsContext.restoreGraphicsState()
    let name = scale == 1 ? "background.png" : "background@2x.png"
    try image.representation(using: .png, properties: [:])!.write(to: output.appendingPathComponent(name))
}
