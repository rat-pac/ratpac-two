// Uses the CRY generator (if installed) to generate cosmic-ray
// particle showers. CRY is available at http://nuclear.llnl.gov/simulation
#include <G4Event.hh>
#include <RAT/Log.hh>
#include <RAT/VertexGen_CRY.hh>

namespace RAT {

VertexGen_CRY::VertexGen_CRY(const char *arg_dbname) : GLG4VertexGen(arg_dbname) {}

void VertexGen_CRY::GeneratePrimaryVertex(G4Event *event, G4ThreeVector &dx, G4double dt) {
  cry.Draw(shower);
  cry.AddShowerToEvent(event, shower, dx, dt);
  shower.Clear();
}

void VertexGen_CRY::SetState(G4String newValues) {
  if (newValues.length() == 0) {
    info << "Current state of this VertexGen_CRY: " << GetState() << newline;
  }
}

G4String VertexGen_CRY::GetState() { return G4String(""); }

}  // namespace RAT
