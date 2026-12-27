// icon.swift : makes the macOS icon from a picture. swift tools/icon.swift icon.png src/icon.icns [x y size]
// The square of the picture that starts at x, y (from the top left, in pixels) is cut to the shape and margins of a macOS icon, with its shadow, in every size the system asks for.
import SwiftUI

let a = CommandLine.arguments, n = a.dropFirst(3).compactMap(Double.init), crop = n.count == 3 ? CGRect(x: n[0], y: n[1], width: n[2], height: n[2]) : CGRect(x: 88, y: 54, width: 800, height: 800)
guard a.count > 2, let src = CGImageSourceCreateWithURL(URL(fileURLWithPath: a[1]) as CFURL, nil), let all = CGImageSourceCreateImageAtIndex(src, 0, nil), let cut = all.cropping(to: crop) else { print("usage: swift tools/icon.swift picture.png out.icns [x y size]"); exit(1) }

func icon(_ size: Int) -> CGImage { // drawn on Apple's grid of 1024: a tile of 824 with corners of 185.4
    let c = CGContext(data: nil, width: size, height: size, bitsPerComponent: 8, bytesPerRow: 0, space: CGColorSpace(name: CGColorSpace.sRGB)!, bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)!, k = CGFloat(size) / 1024
    c.scaleBy(x: k, y: k); c.interpolationQuality = .high; let tile = CGRect(x: 100, y: 100, width: 824, height: 824), shape = RoundedRectangle(cornerRadius: 185.4, style: .continuous).path(in: tile).cgPath
    c.saveGState(); c.setShadow(offset: CGSize(width: 0, height: -12 * k), blur: 28 * k, color: CGColor(gray: 0, alpha: 0.35)); c.addPath(shape); c.setFillColor(CGColor(gray: 0.85, alpha: 1)); c.fillPath(); c.restoreGState()
    c.addPath(shape); c.clip(); c.draw(cut, in: tile); return c.makeImage()! }

let set = FileManager.default.temporaryDirectory.appendingPathComponent("openski-\(getpid()).iconset"); try! FileManager.default.createDirectory(at: set, withIntermediateDirectories: true); defer { try? FileManager.default.removeItem(at: set) }
for s in [16, 32, 128, 256, 512] { for x in [1, 2] { let d = CGImageDestinationCreateWithURL(set.appendingPathComponent("icon_\(s)x\(s)\(x == 2 ? "@2x" : "").png") as CFURL, "public.png" as CFString, 1, nil)!; CGImageDestinationAddImage(d, icon(s * x), nil); CGImageDestinationFinalize(d) } }
let p = Process(); p.executableURL = URL(fileURLWithPath: "/usr/bin/iconutil"); p.arguments = ["-c", "icns", set.path, "-o", a[2]]; try! p.run(); p.waitUntilExit()
if p.terminationStatus != 0 { try? FileManager.default.removeItem(at: set); exit(1) }
