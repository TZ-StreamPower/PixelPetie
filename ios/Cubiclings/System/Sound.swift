import AVFoundation

/// Tiny 8-bit sound effects, synthesised at launch so the app ships no audio files (PRD 4.13).
/// Uses the ambient session category, so the ring/silent switch mutes them.
enum Sound {
    enum Effect: CaseIterable {
        case clockIn, coins, hire, hop
    }

    private static var players: [Effect: AVAudioPlayer] = [:]
    private static var prepared = false

    /// Also plays the matching haptic (which has its own setting).
    @MainActor
    static func play(_ effect: Effect) {
        Haptics.play(effect)
        guard UserDefaults.standard.object(forKey: "soundOn") as? Bool ?? true else { return }
        if !prepared { prepare() }
        guard let player = players[effect] else { return }
        player.currentTime = 0
        player.play()
    }

    private static func prepare() {
        prepared = true
        try? AVAudioSession.sharedInstance().setCategory(.ambient)
        for effect in Effect.allCases {
            if let player = try? AVAudioPlayer(data: wav(notes(effect))) {
                player.volume = 0.35
                player.prepareToPlay()
                players[effect] = player
            }
        }
    }

    /// (frequency Hz, seconds); 0 Hz is a rest.
    static func notes(_ effect: Effect) -> [(Double, Double)] {
        switch effect {
        case .clockIn: return [(1760, 0.03), (0, 0.03), (1760, 0.03)]
        case .coins: return [(988, 0.07), (1319, 0.18)]
        case .hire: return [(523, 0.07), (659, 0.07), (784, 0.07), (1047, 0.14)]
        case .hop: return [(392, 0.09), (523, 0.09), (659, 0.09), (784, 0.09), (0, 0.04), (659, 0.08), (1047, 0.3)]
        }
    }

    /// 16-bit mono WAV of square waves with a short decay on each note.
    static func wav(_ notes: [(Double, Double)], rate: Int = 22_050) -> Data {
        var samples: [Int16] = []
        for (freq, seconds) in notes {
            let count = Int(Double(rate) * seconds)
            for i in 0..<count {
                guard freq > 0 else { samples.append(0); continue }
                let t = Double(i) / Double(rate)
                let square: Double = (t * freq).truncatingRemainder(dividingBy: 1) < 0.5 ? 1 : -1
                let envelope = max(0, 1 - Double(i) / Double(count)) * 0.6 + 0.4 * (i < count - 64 ? 1 : 0)
                samples.append(Int16(square * envelope * 6000))
            }
        }
        var data = Data()
        func put<T: FixedWidthInteger>(_ v: T) { withUnsafeBytes(of: v.littleEndian) { data.append(contentsOf: $0) } }
        let bytes = samples.count * 2
        data.append(contentsOf: Array("RIFF".utf8)); put(UInt32(36 + bytes))
        data.append(contentsOf: Array("WAVEfmt ".utf8)); put(UInt32(16)); put(UInt16(1)); put(UInt16(1))
        put(UInt32(rate)); put(UInt32(rate * 2)); put(UInt16(2)); put(UInt16(16))
        data.append(contentsOf: Array("data".utf8)); put(UInt32(bytes))
        for s in samples { put(s) }
        return data
    }
}
