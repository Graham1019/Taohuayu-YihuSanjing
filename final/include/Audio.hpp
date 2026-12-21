#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <glm/glm.hpp>

namespace grove {
class Wind;
struct LakeSound {
    bool live=false,sheltered=false,stone=false;
    float brightness=1,rain=0,snow=0,fog=0,wind=0,boat=0,stroke=0;
    // The snow in the air and the snow underfoot can outlast one another.
    float wet=0,snowpack=0;
    glm::vec3 chime{},bird{},splash{},cat{};
    unsigned bellSerial=0,tapSerial=0,catSerial=0;
    float bellAge=99,obstruction=0;
    bool paced=false,soleSheltered=false,soleStone=false;
    unsigned soleSerial=0;
    glm::vec3 sole{};
};
struct SoundState {
    glm::vec3 eye{}, right{1,0,0}, shore{};
    glm::vec4 season{1,0,0,0}; // spring, summer, autumn, winter weights
    bool paused=false, walking=false, island=true;
    std::uint64_t sceneEpoch=0; // changes on ownership transfer, including stress mode
    std::uint64_t passage=0;    // unique nonzero request during the whole transition
    float passageTime=0;         // effect clock in seconds, independent of the simulation
    LakeSound lake{};
};

// All times are wall seconds relative to the start of the same run.
// Playback false avoids opening a device. A .wav path still records the mix.
class Audio {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    explicit Audio(bool playback=true, const std::filesystem::path& wav={});
    ~Audio();
    void update(double elapsed, const SoundState&, const Wind&);
    void finish(double elapsed); // flush optional 48 kHz stereo PCM capture
    void toggleMute();
    void adjust(float delta);
    bool ready() const;
    bool muted() const;
    float volume() const; // 0..1, independent of mute
    unsigned active() const;
    std::uint64_t events() const;
    std::uint64_t playbackFrames() const; // stereo frames synthesized for the output device
};
}
