#include <G4ExceptionSeverity.hh>
#include <RAT/BetaFunction.hh>
#include <RAT/FermiFunction.hh>
#include <Randomize.hh>
#include <algorithm>
#include <globals.hh>
#include <iostream>
#include <string>

namespace RAT {

BetaFunction::BetaFunction() { Reset(); }

BetaFunction::BetaFunction(const std::string Name) {
  Reset();
  SetName(Name);
}

BetaFunction::BetaFunction(const std::string Name, double A, double Z, int reac, double tau) {
  Reset();
  SetTarget(Name, A, Z, reac, tau);
}

BetaFunction::~BetaFunction() { Reset(); }

void BetaFunction::Reset() {
  SetName("\0");
  SetCharge(0.);
  SetTargetMass(0.);
  SetDecayType(DecayBeta);
  SetNeutrinoMass(0.);
  SetLifeTime(0.);

  SetVerbose(false);
  SetProbabilityCulmulative(true);
  SetScreening(false);
  NumberOfBranches = 0;
  nGenerated = 0;
  nTime = 0.;
}

void BetaFunction::Show() {
  printf("Target Name       : %s \n", GetName().c_str());
  printf("Target Mass       : %f \n", GetTargetMass());
  printf("Target Charge     : %f \n", GetCharge());
  printf("Decay  Type       : %d \n", GetDecayType());
  printf("Target Lifetime   : %f \n", GetLifeTime());
  printf("Neutrino Mass     : %f \n", GetNeutrinoMass());
  printf("Number of Branches: %d \n", GetNBranches());
  printf("Branch Prob. \t Spin \t Endpoint \t NGammas \t Energies \n");

  int nBr = GetNBranches();
  if (nBr > 0) {
    for (int i = 0; i < nBr; i++) {
      printf("%f \t", GetBranch(i));
      printf("%d \t", GetSpin(i));
      printf("%f \t", GetEndPoint(i));
      // Gammas follow the beta or alpha, if the decay has one
      int first = (GetDecayType() == DecayGamma) ? 0 : 1;
      int nP = GetNParticles(i);
      printf("%d \t", nP - first);
      for (int j = first; j < nP; j++) {
        printf("%f \t", GetEnergy(i, j));
      }
      printf(" \n");
    }
    printf(" \n");
  }
}

void BetaFunction::SetTarget(const std::string Name, double Z, double A, int reaction, double tau) {
  SetName(Name);
  SetTargetMass(A);
  SetCharge(Z);
  SetDecayType(reaction);
  SetNeutrinoMass(0.);
  SetLifeTime(tau);
}

void BetaFunction::SetBranches(double Branch, int Spin, double EndPoint, const double Corr[3]) {
  int iZ = (int)GetCharge();
  if (iZ == 0) {
    printf("No charge has been set. \n");
    return;
  }

  int nBr = GetNBranches();

  ParticleBranch[nBr] = Branch;
  ParticleSpin[nBr] = Spin;
  ParticleEndPoint[nBr] = EndPoint;
  ShapeCorrection[nBr].assign(Corr, Corr + 3);
  SpectrumCDF.erase(nBr);

  if (GetDecayType() == DecayGamma) {
    // Electron captures and isomeric transitions have no primary beta or alpha
    NumberOfParticles[nBr] = 0;
  } else {
    NumberOfParticles[nBr] = 1;
    ParticleEnergy[nBr][0] = EndPoint;
    if (GetDecayType() != DecayAlpha) SetDecayType(iZ > 0 ? DecayBeta : DecayEC);
    ParticleID[nBr][0] = GetDecayType();
  }
  NumberOfBranches++;
}

void BetaFunction::RemoveBranch(int iBranch) {
  ParticleBranch.erase(iBranch);
  ParticleSpin.erase(iBranch);
  ParticleEndPoint.erase(iBranch);
  ParticleID.erase(iBranch);
  ParticleEnergy.erase(iBranch);
  NumberOfParticles.erase(iBranch);
  ShapeCorrection.erase(iBranch);
  SpectrumCDF.erase(iBranch);
  NumberOfBranches--;
}

void BetaFunction::SetGammas(int iBranch, int pid, double energy) {
  int iParticle = GetNParticles(iBranch);
  ParticleID[iBranch][iParticle] = pid;
  ParticleEnergy[iBranch][iParticle] = energy;
  NumberOfParticles[iBranch]++;
}

void BetaFunction::SetGammas(double energy) {
  int iBranch = GetNBranches() - 1;
  int iParticle = GetNParticles(iBranch);

  ParticleID[iBranch][iParticle] = DecayGamma;
  ParticleEnergy[iBranch][iParticle] = energy;
  NumberOfParticles[iBranch]++;
}

void BetaFunction::SetParticleID(int iBranch, int n, int id) {
  if ((iBranch > NumberOfBranches) || (iBranch < 0)) {
    ErrorLog(2);
    return;
  }
  ParticleID[iBranch][n] = id;
}

void BetaFunction::SetTargetMass(double A) {
  TargetMass = 0.;
  double Z = GetCharge();
  if ((A < 1) && (Z > 0)) {
    TargetMass = 1.82 + 1.90 * Z + 0.01271 * pow(Z, 2) - 0.00006 * pow(Z, 3);
  } else {
    TargetMass = A;
  }
}

double BetaFunction::GetParentMass() { return GetTargetMass() + (GetDecayType() == DecayAlpha ? 4. : 0.); }

double BetaFunction::GetParentCharge() {
  double Z = fabs(GetCharge());
  switch (GetDecayType()) {
    case DecayAlpha:
      return Z + 2.;
    case DecayBeta:
      return Z - 1.;
    case DecayEC:
      return Z + 1.;
    default:  // electron capture if the charge is negative, else an isomeric transition
      return GetCharge() < 0. ? Z + 1. : Z;
  }
}

double BetaFunction::SampleBetaEnergy(int iBranch) {
  const int nBins = 1000;
  const double dE = GetEndPoint(iBranch) / nBins;

  std::vector<double> &cdf = SpectrumCDF[iBranch];
  if (cdf.empty()) {
    std::vector<double> spectrum(nBins, 0.);
    // The shape calculation cuts off below the screening potential, where the
    // real spectrum does not vanish. Go down in energy and extend the last
    // non-zero value to zero energy.
    double last = 0.;
    for (int i = nBins - 1; i >= 0; i--) {
      double F = GetValue(ElectronMass + (i + 0.5) * dE, iBranch);
      if (F > 0.) last = F;
      spectrum[i] = last;
    }
    cdf.assign(nBins + 1, 0.);
    for (int i = 0; i < nBins; i++) cdf[i + 1] = cdf[i] + spectrum[i];
    if (!(cdf[nBins] > 0.) || !std::isfinite(cdf[nBins])) {
      G4Exception(__FILE__, "BetaFunction Spectrum Error", FatalException,
                  ("invalid beta spectrum for branch " + std::to_string(iBranch + 1) + " of " + GetName()).c_str());
    }
  }

  double r = GetRandomNumber() * cdf[nBins];
  int bin = std::upper_bound(cdf.begin(), cdf.end(), r) - cdf.begin() - 1;
  bin = std::min(std::max(bin, 0), nBins - 1);
  double width = cdf[bin + 1] - cdf[bin];
  double fraction = width > 0. ? (r - cdf[bin]) / width : 0.5;
  return (bin + fraction) * dE;
}

int BetaFunction::GetNParticles(int iBranch) {
  if ((iBranch > NumberOfBranches) || (iBranch < 0)) {
    ErrorLog(1);
    return iBAD;
  }
  return NumberOfParticles[iBranch];
}

int BetaFunction::GetParticleID(int iBranch, int n) {
  int id;
  if ((iBranch > NumberOfBranches) || (iBranch < 0)) {
    ErrorLog(2);
    return iBAD;
  }
  if (n > NumberOfParticles[iBranch]) {
    id = NullParticle;
  } else {
    id = ParticleID[iBranch][n];
  }
  return id;
}

int BetaFunction::GetSpin(int iBranch) {
  if ((iBranch > NumberOfBranches) || (iBranch < 0)) {
    ErrorLog(0);
    return iBAD;
  }
  return ParticleSpin[iBranch];
}

double BetaFunction::GetBranch(int iBranch) {
  if ((iBranch > NumberOfBranches) || (iBranch < 0)) {
    ErrorLog(0);
    return iBAD;
  }
  return ParticleBranch[iBranch];
}

double BetaFunction::GetEndPoint(int iBranch) {
  if ((iBranch > NumberOfBranches) || (iBranch < 0)) {
    ErrorLog(0);
    return iBAD;
  }
  return ParticleEndPoint[iBranch];
}

double BetaFunction::GetEnergy(int iBranch, int n) {
  double energy = 0.;
  if ((iBranch > NumberOfBranches) || (iBranch < 0)) {
    ErrorLog(2);
    return iBAD;
  }

  if (n > NumberOfParticles[iBranch]) {
    return energy;
  } else {
    energy = ParticleEnergy[iBranch][n];
  }

  return energy;
}

double BetaFunction::GetValue(double energy, int iBranch) {
  double Value = 0.;
  int iBeta = GetParticleID(iBranch, 0);

  if ((iBeta != DecayEC) && (iBeta != DecayBeta)) return Value;

  int iSpin = GetSpin(iBranch);
  double Z = fabs(GetCharge());  // negative for positron emission; iBeta carries the sign
  double A = GetTargetMass();
  double nu = GetNeutrinoMass();
  double ePoint = GetEndPoint(iBranch);
  double W0 = 1. + ePoint / ElectronMass;
  double W = energy / ElectronMass;
  Value = Nucl_Beta(iBeta, Z, A, W, W0, iSpin, nu, ShapeCorrection[iBranch].data(), GetScreening());
  return Value;
}

void BetaFunction::GenerateEvent() {
  for (int i = 0; i < PartMax; i++) {
    En[i] = 0.;
    IDn[i] = 0;
  }

  int iBr = GetNBranches();
  int itag = 0;
  double prob = 0.;
  double r = GetRandomNumber();

  for (int i = 0; i < iBr; i++) {
    if (isCulmulative) {
      prob = GetBranch(i);
    } else {
      prob = prob + GetBranch(i);
    }
    if (r < prob) {
      itag = i;
      break;
    }
  }

  int nP = GetNParticles(itag);
  for (int n = 0; n < nP; n++) {
    int id = GetParticleID(itag, n);
    double energy = GetEnergy(itag, n);
    if ((id == DecayBeta) || (id == DecayEC)) {
      energy = SampleBetaEnergy(itag);
    } else if ((id == DecayGamma) && (energy < 0.)) {
      // A negative gamma energy stands for a conversion electron
      id = DecayBeta;
      energy = -energy;
    }
    IDn[n] = id;
    En[n] = energy;
  }
  SetEventTime();
  nGenerated = nP;
}

void BetaFunction::SetEventTime() {
  double tau = GetLifeTime();
  double r = GetRandomNumber();
  nTime = -tau * log(r) / log(2.);
}

int BetaFunction::GetEventID(int n) {
  if (n > nGenerated) {
    ErrorLog(3);
    return iBAD;
  }
  return IDn[n];
}

double BetaFunction::GetEventEnergy(int n) {
  if (n > nGenerated) {
    ErrorLog(3);
    return iBAD;
  }
  return En[n];
}

double BetaFunction::GetEventTotE() {
  int nG = GetNGenerated();
  double eTot = 0.;

  for (int i = 0; i < nG; i++) {
    eTot = eTot + GetEventEnergy(i);
  }
  return eTot;
}

double BetaFunction::GetRandomNumber(double rmin, double rmax) {
  double rnd = G4UniformRand();  // random number from 0 to 1.
  double value = rmin + (rmax - rmin) * rnd;
  return value;
}

bool BetaFunction::ReadInputFile(const std::string dName) { return ReadInputFile(dName, DecayBeta); }

bool BetaFunction::ReadInputFile(const std::string dName, int iType, bool screen) {
  return ReadInputFile(dName, -1, -1, iType, screen);
}

bool BetaFunction::ReadInputFile(const std::string dName, int iZ, int iA, int iType, bool screen) {
  const int nReadGamma = 6;

  char dummy[80];
  std::string dProbe;
  char tName[80];

  if (iType == DecayAlpha) {
    dProbe = "ALPHA:";
  } else if (iType == DecayGamma) {
    dProbe = "GAMMA:";
  } else {
    dProbe = "DECAY:";
  }

  bool iFound = false;

  int iSpin, nP;
  int Z, A;
  double tau;
  double iBr, W0, eP[nReadGamma], aC[3];

  SetProbabilityCulmulative(true);

  FILE *inputFile = fopen(GetFileName().c_str(), "r");

  if (!inputFile) {
    printf("Error opening file : %s \n", GetFileName().c_str());
    return iFound;
  }

  bool iRead = true;

  while ((iRead) && (!iFound)) {
    iRead = (fscanf(inputFile, "%79s", dummy) > 0);
    std::string iString(dummy);
    if (iRead && iString == dProbe) {
      bool readParseSuccess = fscanf(inputFile, "%79s", tName) == 1;
      readParseSuccess &= fscanf(inputFile, "%d %d %lf", &Z, &A, &tau) == 3;
      if (!readParseSuccess) {
        ThrowParsingException(inputFileName, dName);
      }
      std::string iString2(tName);
      iFound = (dName == iString2);
      iFound = ((iFound) || ((iA == A) && (iZ == Z)));
      if (iFound) {
        if (isVerbose) printf("Reading %s \n \n", tName);
        SetTargetMass((double)A);
        SetCharge((double)Z);
        SetLifeTime((double)tau);
        SetDecayType(iType);
        SetScreening(screen);

        bool iScan = true;
        while (iScan) {
          // Every field has to be numeric. Anything else, such as a comment at the
          // end of a line, would make all subsequent reads fail.
          bool scanParseSuccess = fscanf(inputFile, "%lf %d %lf %d", &iBr, &iSpin, &W0, &nP) == 4;
          for (int j = 0; j < nReadGamma; j++) {
            scanParseSuccess &= fscanf(inputFile, "%lf", &eP[j]) == 1;
          }
          scanParseSuccess &= fscanf(inputFile, "%lf %lf %lf", &aC[0], &aC[1], &aC[2]) == 3;
          if (!scanParseSuccess) {
            ThrowParsingException(inputFileName, dName);
          }
          SetBranches(iBr, iSpin, W0, aC);
          for (int j = 0; j < nReadGamma; j++) {
            if (eP[j] != 0.) SetGammas(eP[j]);
          }
          if (iBr >= 1.) {
            iScan = false;
          }
        }
      }
    }
  }

  fclose(inputFile);

  if (iFound) {
    if (isVerbose) Show();
  }
  return iFound;
}

void BetaFunction::ErrorLog(int iFlag) { printf("Error detected: %d \n", iFlag); }

void BetaFunction::ThrowParsingException(std::string filename, std::string decayName) {
  G4Exception(__FILE__, "BetaFunction Parser Error", FatalException,
              ("failed to parse " + decayName + " in " + filename).c_str());
}

}  // namespace RAT
