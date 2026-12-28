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

let checkWax = CommandLine.arguments.count == 4 && CommandLine.arguments[3] == "wax"
guard CommandLine.arguments.count == 3 || checkWax else { fatalError("Expected dark and lit yard captures") }
let before = readFrame(CommandLine.arguments[1])
let after = readFrame(CommandLine.arguments[2])
if checkWax {
    // Only the board on the vat should light up. Require
    // bright strokes across its width. An obscured centre fails this check.
    var rows: [Int] = []
    var columns: [Int] = []
    for x in 896...1034 {
        var samples = 0
        for y in 628...700 {
            let k = 4*(y*1440+x)
            if after[k] > 165 && after[k+1] > 95 && Int(after[k])-Int(before[k]) > 100 {
                samples += 1
                rows.append(y)
            }
        }
        if samples >= 2 { columns.append(x) }
    }
    guard let first = columns.first, let last = columns.last,
          let top = rows.min(), let bottom = rows.max() else {
        print("Missing wax name on the blue vat")
        exit(1)
    }
    let width = last-first+1
    let counts = (0..<4).map { part in columns.filter { 4*($0-first)/width == part }.count }
    print("Wax strokes x=\(first)...\(last) y=\(top)...\(bottom) columns per quarter \(counts)")
    guard (85...140).contains(width), bottom-top >= 25, counts.allSatisfy({ $0 >= 8 }) else { exit(1) }
    exit(0)
}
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
