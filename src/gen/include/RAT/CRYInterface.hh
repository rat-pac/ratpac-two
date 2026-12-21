// RAT::CRYInterface
//
// Owns a CRY (http://nuclear.llnl.gov/simulation) shower generator configured
// from the CRY ratdb table, and encapsulates CRY's conventions:
//  - CRY particle times are absolute on CRY's own clock, in seconds. Each
//    shower records when its first particle arrives on that clock
//    (firstArrival), and particle times are placed relative to it, so a
//    shower always starts at the time it is given.
//  - CRY positions are in meters on a square plane at z = 0, and energies in
//    MeV.
#ifndef __RAT_CRYInterface__
#define __RAT_CRYInterface__

#include <RAT/Config.hh>
#if CRY_Enabled

#include <CRYGenerator.h>
#include <CRYParticle.h>
#include <CRYSetup.h>

#include <G4Event.hh>
#include <G4ThreeVector.hh>
#include <memory>
#include <vector>

namespace RAT {

class CRYInterface {
 public:
  // One CRY shower. Owns its particles.
  struct Shower {
    Shower() = default;
    Shower(const Shower &) = delete;
    Shower &operator=(const Shower &) = delete;
    ~Shower();
    void Clear();
    bool Empty() const { return particles.empty(); }

    std::vector<CRYParticle *> particles;
    double simTime = 0.0;       // CRY clock after the shower was drawn (s)
    double firstArrival = 0.0;  // CRY clock at the earliest particle (s)
  };

  CRYInterface();
  CRYInterface(const CRYInterface &) = delete;
  CRYInterface &operator=(const CRYInterface &) = delete;

  // Replace the contents of `shower` with the next shower from CRY.
  void Draw(Shower &shower);

  // Add one primary vertex per particle to `event`. The shower plane is
  // centred on `origin`, and the shower's first particle arrives at Geant4
  // time `t0`; the others keep their arrival times relative to it.
  void AddShowerToEvent(G4Event *event, const Shower &shower, const G4ThreeVector &origin, double t0) const;

 private:
  std::unique_ptr<CRYSetup> setup;          // must outlive generator
  std::unique_ptr<CRYGenerator> generator;  // keeps a pointer to setup
};

}  // namespace RAT

#endif  // CRY_Enabled
#endif  // __RAT_CRYInterface__
