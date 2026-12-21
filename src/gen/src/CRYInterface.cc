#include <CLHEP/Units/SystemOfUnits.h>
#include <CRYGenerator.h>
#include <CRYParticle.h>
#include <CRYSetup.h>
#include <CRYUtils.h>

#include <G4Event.hh>
#include <G4ParticleDefinition.hh>
#include <G4ParticleTable.hh>
#include <G4PrimaryParticle.hh>
#include <G4PrimaryVertex.hh>
#include <RAT/CRYInterface.hh>
#include <RAT/DB.hh>
#include <RAT/Log.hh>
#include <Randomize.hh>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

namespace RAT {

CRYInterface::Shower::~Shower() { Clear(); }

void CRYInterface::Shower::Clear() {
  for (auto particle : particles) delete particle;
  particles.clear();
  simTime = 0.0;
  firstArrival = 0.0;
}

CRYInterface::CRYInterface() {
  DBLinkPtr crydb = DB::Get()->GetLink("CRY");
  // Build the relevant configuration components into a string to give to CRY.
  // Particles are returned from a square plane of n x n meters, where n
  // (subboxLength) can be 1, 3, 10, 30, 100, 300. Altitude may be 0, 2100 or
  // 11300 m, latitude -90 to 90.
  std::string date = crydb->GetS("date");
  std::string setupString("");
  setupString.append("returnNeutrons " + std::to_string(crydb->GetZ("returnNeutrons")) + " ");
  setupString.append("returnProtons " + std::to_string(crydb->GetZ("returnProtons")) + " ");
  setupString.append("returnGammas " + std::to_string(crydb->GetZ("returnGammas")) + " ");
  setupString.append("returnElectrons " + std::to_string(crydb->GetZ("returnElectrons")) + " ");
  setupString.append("returnMuons " + std::to_string(crydb->GetZ("returnMuons")) + " ");
  setupString.append("returnPions " + std::to_string(crydb->GetZ("returnPions")) + " ");
  setupString.append("nParticlesMin " + std::to_string(crydb->GetI("nParticlesMin")) + " ");
  setupString.append("nParticlesMax " + std::to_string(crydb->GetI("nParticlesMax")) + " ");
  setupString.append("altitude " + std::to_string(crydb->GetD("altitude")) + " ");
  setupString.append("latitude " + std::to_string(crydb->GetD("latitude")) + " ");
  setupString.append("date " + date + " ");
  setupString.append("subboxLength " + std::to_string(crydb->GetI("subboxLength")) + " ");

  const char *crydata = getenv("CRYDATA");
  if (!crydata) {
    Log::Die("CRY: the CRYDATA environment variable is not set.");
  }
  setup = std::make_unique<CRYSetup>(setupString, std::string(crydata));
  setup->setRandomFunction([]() { return CLHEP::RandFlat::shoot(); });
  generator = std::make_unique<CRYGenerator>(setup.get());
}

void CRYInterface::Draw(Shower &shower) {
  shower.Clear();
  generator->genEvent(&shower.particles);
  shower.simTime = generator->timeSimulated();
  shower.firstArrival = shower.simTime;
  if (!shower.particles.empty()) {
    shower.firstArrival =
        (*std::min_element(shower.particles.begin(), shower.particles.end(), [](CRYParticle *a, CRYParticle *b) {
          return a->t() < b->t();
        }))->t();
  }
}

void CRYInterface::AddShowerToEvent(G4Event *event, const Shower &shower, const G4ThreeVector &origin,
                                    double t0) const {
  for (auto particle : shower.particles) {
    G4ParticleDefinition *pdef = G4ParticleTable::GetParticleTable()->FindParticle(particle->PDGid());
    if (!pdef) {
      warn << "CRY: skipping particle " << CRYUtils::partName(particle->id()) << " (PDG " << particle->PDGid()
           << "), unknown to Geant4" << newline;
      continue;
    }
    // CRY particle times are absolute on CRY's clock (seconds); place them
    // relative to the shower's first particle.
    double time = t0 + (particle->t() - shower.firstArrival) * CLHEP::second;
    G4ThreeVector position =
        origin + G4ThreeVector(particle->x() * CLHEP::m, particle->y() * CLHEP::m, particle->z() * CLHEP::m);

    double mass = pdef->GetPDGMass();
    double totalEnergy = particle->ke() + mass;
    double pmag = std::sqrt(totalEnergy * totalEnergy - mass * mass);
    G4ThreeVector momentum = pmag * G4ThreeVector(particle->u(), particle->v(), particle->w()).unit();

    G4PrimaryVertex *vertex = new G4PrimaryVertex(position, time);
    vertex->SetPrimary(new G4PrimaryParticle(pdef, momentum.x(), momentum.y(), momentum.z(), totalEnergy));
    event->AddPrimaryVertex(vertex);
  }
}

}  // namespace RAT
