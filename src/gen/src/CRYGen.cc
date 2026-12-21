#include <CLHEP/Units/SystemOfUnits.h>

#include <G4Event.hh>
#include <G4ThreeVector.hh>
#include <RAT/CRYGen.hh>
#include <RAT/Factory.hh>
#include <RAT/GLG4PosGen.hh>
#include <RAT/GLG4StringUtil.hh>
#include <RAT/Log.hh>
#include <string>
#include <vector>

namespace RAT {

CRYGen::CRYGen() : stateStr(""), posGen(nullptr), lastSimTime(0.0), showerGap(0.0) {}

CRYGen::~CRYGen() { delete posGen; }

void CRYGen::DrawShower() {
  next = std::make_unique<CRYInterface::Shower>();
  cry.Draw(*next);
  showerGap = (next->simTime - lastSimTime) * CLHEP::second;
  lastSimTime = next->simTime;
}

void CRYGen::ResetTime(double offset) {
  // The event queue needs to know when the next shower comes before it is
  // generated, so draw it now. ResetTime can be called again before the shower
  // is used (e.g. when another generator is added); keep it in that case so no
  // simulated time is lost.
  if (!next) DrawShower();
  nextTime = offset + showerGap;
}

void CRYGen::GenerateEvent(G4Event *event) {
  if (!posGen) {
    Log::Die("CRYGen: no position generator selected. Usage: /generator/add cry POSITION");
  }
  if (!next) DrawShower();

  G4ThreeVector origin;
  posGen->GeneratePosition(origin);
  cry.AddShowerToEvent(event, *next, origin, NextTime());
  next.reset();
}

void CRYGen::SetState(G4String state) {
  state = util_strip_default(state);
  std::vector<std::string> parts = util_split(state, ":");
  if (parts.size() != 1) {
    Log::Die("CRYGen syntax error: '" + state +
             "'. Usage: /generator/add cry POSITION (CRY sets the shower rate, so no time generator is accepted)");
  }
  try {
    delete posGen;
    posGen = nullptr;
    posGen = GlobalFactory<GLG4PosGen>::New(parts[0]);
    stateStr = state;
  } catch (FactoryUnknownID &unknown) {
    warn << "Unknown position generator \"" << unknown.id << "\"" << newline;
  }
}

G4String CRYGen::GetState() const { return stateStr; }

void CRYGen::SetTimeState(G4String /*state*/) {
  warn << "CRYGen: the shower rate is set by CRY; /generator/rate is ignored" << newline;
}

G4String CRYGen::GetTimeState() const { return G4String("CRY cosmic-ray rate"); }

void CRYGen::SetPosState(G4String state) {
  if (posGen)
    posGen->SetState(state);
  else
    warn << "CRYGen error: Cannot set position state, no position generator selected" << newline;
}

G4String CRYGen::GetPosState() const {
  if (posGen)
    return posGen->GetState();
  else
    return G4String("CRYGen error: no position generator selected");
}

}  // namespace RAT
