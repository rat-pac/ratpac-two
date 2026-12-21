#ifndef __RAT_VertexGen_CRY__
#define __RAT_VertexGen_CRY__

#include <RAT/Config.hh>
#if CRY_Enabled

#include <G4Event.hh>
#include <G4ThreeVector.hh>
#include <RAT/CRYInterface.hh>
#include <RAT/GLG4VertexGen.hh>
#include <globals.hh>

namespace RAT {

// Cosmic-ray shower vertex generator for use with the combo generator:
//   /generator/add combo cry:POSITION[:TIME]
// Event spacing and the event UTC follow the RAT time generator, not CRY's
// cosmic-ray rate. Prefer the top-level "cry" generator (CRYGen), which lets
// CRY drive the event timing.
class VertexGen_CRY : public GLG4VertexGen {
 public:
  VertexGen_CRY(const char *arg_dbname = "cry");
  void GeneratePrimaryVertex(G4Event *, G4ThreeVector &, G4double);
  void SetState(G4String newValues);
  G4String GetState();

 private:
  CRYInterface cry;
  CRYInterface::Shower shower;
};

}  // namespace RAT

#endif  // CRY_Enabled
#endif  // __RAT_VertexGen_CRY__
