// RAT::CRYGen
//
// Top-level cosmic-ray shower generator using CRY
// (http://nuclear.llnl.gov/simulation). Usage:
//
//   /generator/add cry POSITION
//   /generator/pos/set ...
//
// POSITION is any position generator; it places the centre of CRY's square
// shower plane (side CRY.subboxLength) once per shower. Unlike the combo
// "cry" vertex generator, the time between showers comes from CRY itself, so
// event spacing, pileup (/generator/event_window) and the event UTC all follow
// the physical cosmic-ray rate. There is no time generator: /generator/rate is
// ignored.
//
// Showers are spaced by CRY's shower (reference) time, so RAT's clock and the
// event UTC follow CRY's clock. Each shower is placed so that its first
// particle arrives at the shower's vertex time (t = 0 for the shower that
// starts an event); the other particles keep their arrival times relative to
// it. CRY delays each shower's first particle by a random amount after its
// reference time, and showers can arrive out of order, but the delays are
// independent and identically distributed, so removing them leaves the
// shower arrivals a Poisson process with the same rate.
//
// CRY's rate is the rate of showers through one subbox. Spreading the plane
// centre over a larger area with a random position generator does not raise
// the rate, so use a point (or small) position generator for physical rates.

#ifndef __RAT_CRYGen__
#define __RAT_CRYGen__

#include <RAT/Config.hh>
#if CRY_Enabled

#include <G4Event.hh>
#include <RAT/CRYInterface.hh>
#include <RAT/GLG4Gen.hh>
#include <RAT/GLG4PosGen.hh>
#include <globals.hh>
#include <memory>

namespace RAT {

class CRYGen : public GLG4Gen {
 public:
  CRYGen();
  virtual ~CRYGen();
  virtual void GenerateEvent(G4Event *event);
  virtual void ResetTime(double offset = 0.0);
  virtual bool IsRepeatable() const { return true; };

  virtual void SetState(G4String state);
  virtual G4String GetState() const;

  virtual void SetTimeState(G4String state);
  virtual G4String GetTimeState() const;
  virtual void SetPosState(G4String state);
  virtual G4String GetPosState() const;

 protected:
  void DrawShower();

  G4String stateStr;
  GLG4PosGen *posGen;
  CRYInterface cry;

  std::unique_ptr<CRYInterface::Shower> next;  // the next shower, drawn ahead of time
  double lastSimTime;                          // CRY clock at the previous shower (s)
  double showerGap;                            // CRY time from the previous shower to `next` (G4 units)
};

}  // namespace RAT

#endif  // CRY_Enabled
#endif  // __RAT_CRYGen__
