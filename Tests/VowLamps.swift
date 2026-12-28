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

let watch = CommandLine.arguments.count == 4 && CommandLine.arguments[3] == "watch"
let hives = CommandLine.arguments.count == 4 && CommandLine.arguments[3] == "hives"
let checkWax = CommandLine.arguments.count == 4 && CommandLine.arguments[3] == "wax"
let fish = CommandLine.arguments.count == 4 && CommandLine.arguments[3] == "fish"
let book = CommandLine.arguments.count == 4 && CommandLine.arguments[3] == "register"
let desk = CommandLine.arguments.count == 4 && CommandLine.arguments[3] == "desk"
let needle = CommandLine.arguments.count == 6 && CommandLine.arguments[5] == "needle"
guard CommandLine.arguments.count == 3 || needle || watch || hives || desk || fish || checkWax || book else { fatalError("Expected dark and lit yard captures") }
let before = readFrame(CommandLine.arguments[1])
let after = readFrame(CommandLine.arguments[2])
if watch {
    // Separate the three spans and count distinct bright cores rather
    // than accepting an exposure change across the whole courtyard.
    for span in [105..<440, 440..<685, 685..<996] {
        var centres: [Int] = []
        var run = 0
        for x in span {
            var bright = 0
            for y in 260..<565 {
                let i = 4*(y*1440+x)
                if after[i] > 220 && after[i+1] > 155 &&
                   Int(after[i+1]) - Int(before[i+1]) > 85 { bright += 1 }
            }
            if bright >= 7 { run += 1; continue }
            if run >= 7 { centres.append(x - run/2) }
            run = 0
        }
        print("High Watch lamp centres", centres)
        guard centres.count == 5 && zip(centres, centres.dropFirst()).allSatisfy({
            (27...47).contains($1 - $0)
        }) else { print("Missing or merged High Watch lamps"); exit(1) }
    }
    exit(0)
}
if hives {
    // Each hive needs its own cluster of warm points, away from the HUD and nameplate.
    for (cx, cy) in [(402,470), (720,382), (1038,305)] {
        var count = 0
        for y in cy-104..<cy+104 {
            for x in cx-136..<cx+136 {
                let i = 4*(1440*y+x)
                if after[i] > 206 && after[i+1] > 158 && after[i+2] < 175 &&
                   Int(after[i+1]) - Int(before[i+1]) > 64 { count += 1 }
            }
        }
        print("Goldwing pixels", count)
        guard count > 18 else { fatalError("A hive did not answer the bell") }
    }
    exit(0)
}
if needle {
    let north = readFrame(CommandLine.arguments[4])
    // The distant ridges and sea are blue-grey. A foreground flower can fill this view.
    var clear = 0
    for y in stride(from: 220, to: 430, by: 3) {
        for x in stride(from: 420, to: 1120, by: 3) {
            let i = 4*(1440*y+x)
            if north[i] < north[i+1] && north[i+1] <= north[i+2] && north[i+2] > 60 { clear += 1 }
        }
    }
    print("Northern sightline", clear)
    guard clear > 14000 else { fatalError("Foreground obscures the northern sound") }
    let arch = readFrame(CommandLine.arguments[3])
    func blue(_ x: Int, _ y: Int) -> Int {
        var total = 0
        for row in y-8...y+8 {
            for col in x-8...x+8 { total += Int(arch[4*(1440*row+col)+2]) }
        }
        return total / 289
    }
    for x in [680,720] {
        for y in [310,340] {
            let gap = blue(x,y) - max(blue(x,220),blue(560,y),blue(880,y))
            print("Arch contrast", gap)
            guard gap > 8 else { fatalError("Needle opening obscured") }
        }
    }
    for centre in [269,1170] {
        var lit = 0
        for y in 110..<200 {
            for x in centre-50..<centre+50 {
                let i = 4*(1440*y+x)
                if after[i] > 185 && Int(after[i])-Int(before[i]) > 95 && after[i+1] > 120 { lit += 1 }
            }
        }
        print("Needle lamp pixels", lit)
        guard lit > 1200 else { fatalError("Missing lamp response") }
    }
    exit(0)
}
if desk {
    // The model close-up uses the same framing before and after the beacon.
    // Check for ink in the middle of the left page, away from its illuminated border.
    for frame in [before, after] {
        var strokes = 0
        for y in 407..<529 {
            for x in 434..<661 {
                let i = (1440*y+x)*4
                if frame[i+1] < 185 { strokes += 1 }
            }
        }
        print("World ink pixels", strokes)
        guard strokes > 300 else { fatalError("Blank physical register") }
    }
    var amber = 0
    for y in 361..<427 {
        for x in 1092..<1146 {
            let i = (1440*y+x)*4
            if Int(after[i])-Int(before[i]) > 90 && after[i+1] > 130 { amber += 1 }
        }
    }
    print("New amber pixels", amber)
    guard amber > 1500 else { fatalError("Register lamp stayed dark") }
    exit(0)
}
if book {
    // The red correction crosses the right leaf. Its left extension is clear of type.
    for frame in [before, after] {
        var edges = 0
        for y in 600..<656 {
            for x in 166..<610 {
                let i = (1440*y+x)*4
                if abs(Int(frame[i])-Int(frame[i+4])) > 65 { edges += 1 }
            }
        }
        print("Engraving edges", edges)
        guard edges > 150 else { fatalError("Unresolved engraved houses") }
    }
    var marks = 0
    for y in 362..<388 {
        for x in 900..<951 {
            let i = (1440*y+x)*4
            if Int(before[i+1])-Int(after[i+1]) > 60 { marks += 1 }
        }
    }
    print("Clerk marks", marks)
    guard marks > 32 else { fatalError("Missing ink correction") }
    exit(0)
}
if fish {
    // The matching cameras place each hanging fish 85 pixels apart. Count
    // newly dyed silk near each eye, away from the swaying tips and the hero.
    var visible = 0
    for i in -3...3 {
        let x = 720 + i*85
        let y = 367 - i*i*5
        var count = 0
        for row in y...(y+58) {
            for col in (x-25)...(x+25) {
                let k = (row*1440+col)*4
                func dye(_ frame: [UInt8]) -> Bool {
                    let r=Int(frame[k]), g=Int(frame[k+1]), b=Int(frame[k+2])
                    return i%2 == 0 ? r>92 && r-g>48 && g>b : b>58 && g-r>26 && b-r>32
                }
                if dye(after) && !dye(before) { count += 1 }
            }
        }
        print("Fish",i,"new dyed pixels",count)
        if count >= 160 { visible += 1 }
    }
    exit(visible == 7 ? 0 : 1)
}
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
