// Check the four glass centres in the fixed 1440 x 900 dusk pair.
// No third-party image library is needed on the Mac review machine.
import Foundation
import ImageIO
import CoreGraphics

func readFrame(_ path: String) -> [UInt8] {
    let file = URL(fileURLWithPath: path)
    guard let source = CGImageSourceCreateWithURL(file as CFURL, nil),
          let frame = CGImageSourceCreateImageAtIndex(source, 0, nil),
          frame.width == 1440, frame.height == 900 else {
        fatalError("Invalid yard frame \(path)")
    }
    var rgba = [UInt8](repeating: 0, count: 1440 * 900 * 4)
    rgba.withUnsafeMutableBytes { bytes in
        let bitmap = CGContext(data: bytes.baseAddress, width: 1440, height: 900,
            bitsPerComponent: 8, bytesPerRow: 1440 * 4,
            space: CGColorSpace(name: CGColorSpace.sRGB)!,
            bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)!
        bitmap.draw(frame, in: CGRect(x: 0, y: 0, width: 1440, height: 900))
    }
    return rgba
}

guard CommandLine.arguments.count == 3 else { fatalError("Expected dark and lit yard captures") }
let before = readFrame(CommandLine.arguments[1])
let after = readFrame(CommandLine.arguments[2])
// Average a small interior patch to tolerate temporal AA and camera jitter.
// Record the red and green response so a bright blue sky cannot count as a flame.
for (x,y) in [(217,119), (1187,122), (506,356), (913,357)] {
    var warm = 0
    for j in (y-4)...(y+4) {
        for i in (x-4)...(x+4) {
            let offset = (j*1440+i)*4
            if after[offset] > 190 && after[offset+1] > 140 &&
                Int(after[offset])-Int(before[offset]) > 100 { warm += 1 }
        }
    }
    print("Brinefold lamp (\(x),\(y)) lit pixels \(warm)/81")
    if warm < 45 { exit(1) }
}
