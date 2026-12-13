#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace moon {

enum class Mission : uint8_t { Case, Survey, Circuit };
enum class Care : uint8_t { Feed, Play, Rest };

constexpr uint32_t SolSeconds = 24u * 60u * 60u;
constexpr uint8_t ArchiveSlots = 14;
constexpr uint8_t SocialCount = 24;

inline uint32_t mix(uint32_t n) {
  n ^= n >> 16;
  n *= 0x7feb352du;
  n ^= n >> 15;
  n *= 0x846ca68bu;
  return n ^ (n >> 16);
}

inline uint32_t crc32(const uint8_t* data, size_t size) {
  uint32_t crc = 0xffffffffu;
  while (size--) {
    crc ^= *data++;
    for (int bit = 0; bit < 8; bit++) crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}

struct Progress {
  uint32_t seed;
  uint32_t sol;
  uint32_t solSeconds;
  uint32_t credits;
  uint32_t careerClears;
  uint16_t stamps;
  uint8_t done;
  uint8_t charge;
  uint8_t spark;
  uint8_t rest;
  uint8_t secondsToCare;
  uint8_t route;
  uint8_t resolution;
  uint8_t carry;
  uint64_t paths;
  uint32_t heard;
  uint8_t bond[2];
  uint8_t lastTopic[2]; // One-based scene index, zero means no conversation yet.
  uint8_t lastReply[2]; // 1 or 2, matching the two replies on screen.
  bool pendingSol() const { return solSeconds >= SolSeconds; }
  bool grown() const { return careerClears >= 6; }
  uint8_t difficulty() const { return careerClears >= 15 ? 3 : (grown() ? 2 : 1); }
  uint16_t site() const { return (sol - 1) % ArchiveSlots; }

  static Progress start(uint32_t seed) {
    return {seed, 1, 0, 0, 0, 0, 0, 82, 80, 90, 0, 0, 0, 0, 0, 0, {}, {}, {}};
  }
  bool remembers(unsigned topic) const { return heard & (1u << topic); }
  void remember(uint8_t visitor, uint8_t topic, uint8_t reply) {
    if(!remembers(topic)) {
      heard |= 1u<<topic;
      if(bond[visitor]<12) ++bond[visitor];
    }
    lastTopic[visitor]=topic+1;
    lastReply[visitor]=reply;
  }
  uint32_t missionSeed(Mission mission, uint8_t lap = 0) const {
    return mix(seed ^ (sol * 0x9e3779b9u) ^ ((uint8_t(mission) + 1u) * 0x85ebca6bu)
               ^ (lap * 0xc2b2ae35u) ^ (route * 0x153c8b75u) ^ (carry * 0x92e6c193u));
  }
  uint8_t required() const { return route==1 ? 3 : 5; }
  bool canResolve() const { return route && !resolution && (done & required())==required(); }
  bool chooseRoute(uint8_t pick) {
    if(route || pick<1 || pick>2) return false;
    route=pick;
    return true;
  }
  uint8_t outcome() const { return (route-1)*2+resolution-1; }
  bool found(unsigned siteIndex,unsigned choice) const {
    return paths & (uint64_t(1)<<(siteIndex*4+choice));
  }
  bool chooseResolution(uint8_t pick) {
    if(!canResolve() || pick<1 || pick>2) return false;
    resolution=pick;
    const unsigned shift=site()*4+outcome();
    if(!found(site(),outcome())) credits=fillCredit(credits,25);
    paths|=uint64_t(1)<<shift;
    stamps|=1u<<site();
    return true;
  }
  void advanceSol() {
    if (sol != UINT32_MAX) ++sol;
    solSeconds = 0;
    done = 0;
    carry=resolution;
    route=resolution=0;
  }
  void tick(uint32_t seconds, bool atHabitat) {
    solSeconds += seconds > SolSeconds - solSeconds ? SolSeconds - solSeconds : seconds;
    if (!atHabitat) return;
    const uint32_t care = seconds / 40 + (seconds % 40 + secondsToCare) / 40;
    secondsToCare = (seconds % 40 + secondsToCare) % 40;
    charge = care < charge ? charge - care : 0;
    spark = care < spark ? spark - care : 0;
    rest = care < rest ? rest - care : 0;
  }
  static uint8_t fillMeter(uint8_t old, uint8_t points) {
    return old + points < 100 ? old + points : 100;
  }
  void care(Care choice) {
    if (choice == Care::Feed) charge = fillMeter(charge, 25);
    if (choice == Care::Play) spark = fillMeter(spark, 24);
    if (choice == Care::Rest) rest = fillMeter(rest, 32);
  }
  bool cleared(Mission mission) const { return done & (1u << uint8_t(mission)); }
  bool claim(Mission mission) {
    if (cleared(mission)) return false;
    done |= 1u << uint8_t(mission);
    if (careerClears != UINT32_MAX) ++careerClears;
    credits = fillCredit(credits, 15);
    spark = fillMeter(spark, 14);
    return true;
  }
  static uint32_t fillCredit(uint32_t old, uint32_t points) {
    return old <= UINT32_MAX - points ? old + points : UINT32_MAX;
  }
  bool valid() const {
    return sol != 0 && solSeconds <= SolSeconds && !(done & ~7u) &&
      !(stamps >> ArchiveSlots) && charge <= 100 && spark <= 100 && rest <= 100 &&
      secondsToCare < 40 && route<=2 && resolution<=2 && carry<=2 &&
      (!resolution || (route && (done & required())==required() && found(site(),outcome()))) &&
      !(paths >> (ArchiveSlots*4)) && !(heard>>SocialCount) &&
      bond[0]<=12 && bond[1]<=12 && lastTopic[0]<=SocialCount && lastTopic[1]<=SocialCount &&
      lastReply[0]<=2 && lastReply[1]<=2 &&
      (bool(lastTopic[0])==bool(lastReply[0])) && (bool(lastTopic[1])==bool(lastReply[1])) &&
      (!lastTopic[0] || remembers(lastTopic[0]-1)) && (!lastTopic[1] || remembers(lastTopic[1]-1));
  }
};

// Explicit byte layout keeps padding/compiler changes out of persisted records.
constexpr size_t LegacySaveBytes = 39;
constexpr size_t BranchSaveBytes = 50;
constexpr size_t SaveBytes = 60;
inline void write32(uint8_t* p, uint32_t v) {
  for (int i = 0; i < 4; ++i) p[i] = uint8_t(v >> (i * 8));
}
inline uint32_t read32(const uint8_t* p) {
  return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}
inline void encode(const Progress& p, uint32_t seq, uint8_t* buffer) {
  memcpy(buffer, "MS03", 4);
  write32(buffer + 4, seq);
  write32(buffer + 8, p.seed);
  write32(buffer + 12, p.sol);
  write32(buffer + 16, p.solSeconds);
  write32(buffer + 20, p.credits);
  write32(buffer + 24, p.careerClears);
  buffer[28] = p.stamps;
  buffer[29] = p.stamps >> 8;
  buffer[30] = p.done;
  buffer[31] = p.charge;
  buffer[32] = p.spark;
  buffer[33] = p.rest;
  buffer[34] = p.secondsToCare;
  buffer[35]=p.route;
  buffer[36]=p.resolution;
  buffer[37]=p.carry;
  write32(buffer+38,uint32_t(p.paths));
  write32(buffer+42,uint32_t(p.paths>>32));
  write32(buffer+46,p.heard);
  memcpy(buffer+50,p.bond,2);
  memcpy(buffer+52,p.lastTopic,2);
  memcpy(buffer+54,p.lastReply,2);
  write32(buffer+56,crc32(buffer,56));
}
inline bool decode(const uint8_t* buffer, size_t size, Progress& result, uint32_t& seq) {
  const bool legacy=size==LegacySaveBytes && !memcmp(buffer,"MS01",4);
  const bool branching=size==BranchSaveBytes && !memcmp(buffer,"MS02",4);
  if (!legacy && !branching && (size!=SaveBytes || memcmp(buffer,"MS03",4))) return false;
  if(read32(buffer+size-4)!=crc32(buffer,size-4)) return false;
  Progress p = {read32(buffer + 8), read32(buffer + 12), read32(buffer + 16),
    read32(buffer + 20), read32(buffer + 24), uint16_t(buffer[28] | buffer[29] << 8),
    buffer[30], buffer[31], buffer[32], buffer[33], buffer[34], 0, 0, 0, 0, 0, {}, {}, {}};
  if(!legacy) {
    p.route=buffer[35]; p.resolution=buffer[36]; p.carry=buffer[37];
    p.paths=read32(buffer+38) | (uint64_t(read32(buffer+42))<<32);
  }
  if(!legacy && !branching) {
    p.heard=read32(buffer+46);
    memcpy(p.bond,buffer+50,2);
    memcpy(p.lastTopic,buffer+52,2);
    memcpy(p.lastReply,buffer+54,2);
  }
  if (!p.valid()) return false;
  result = p;
  seq = read32(buffer + 4);
  return true;
}
inline bool newer(uint32_t a, uint32_t b) { return a != b && uint32_t(a - b) < 0x80000000u; }

}
