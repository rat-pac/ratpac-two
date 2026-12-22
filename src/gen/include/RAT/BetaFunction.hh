#ifndef __RAT_BetaFunction__
#define __RAT_BetaFunction__

// 04-Jan-2006 WGS: Drag this code into the 21st century: use CLHEP,
// use strings, use STL.

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace RAT {

enum EReactions {
  iBAD = -9999,
  NullParticle = -2,  // for stable particles
  DecayBeta = +1,     // beta minus
  DecayEC = -1,       // positron emission
  DecayGamma = 0,     // gamma emission only: electron capture or isomeric transition
  DecayAlpha = +2
};

class BetaFunction {
  enum EBetaFunctionConsts { PartMax = 1000, BrMax = 1000 };

 public:
  BetaFunction();
  BetaFunction(const std::string Name);
  BetaFunction(const std::string Name, double Z, double A = 0., int reaction = DecayBeta, double tau = 0.);
  ~BetaFunction();

  void Reset();
  void Show();

  void SetTarget(const std::string Name, double Z, double A = 0., int reaction = DecayBeta, double tau = 0.);
  void SetBranches(double Branch, int Spin, double EndPoint, const double Corr[3]);
  void RemoveBranch(int iBranch);
  void SetGammas(int iBranch, int pid, double energy);
  void SetGammas(double energy);
  void SetParticleID(int iBranch, int n, int pid);
  void SetTargetMass(double A);

  int GetNParticles(int iBranch);
  int GetParticleID(int iBranch, int n);
  int GetSpin(int iBranch);

  double GetBranch(int iBranch);
  double GetEndPoint(int iBranch);
  double GetEnergy(int iBranch, int n);
  double GetValue(double energy, int iBranch);

  void GenerateEvent();
  void SetEventTime();

  int GetEventID(int n);
  double GetEventEnergy(int n);
  double GetEventTotE();

  double GetRandomNumber(double rmin = 0., double rmax = 1.);

  bool ReadInputFile(const std::string dName);
  bool ReadInputFile(const std::string dName, int iType, bool screen = false);
  bool ReadInputFile(const std::string dName, int iZ, int iA, int iType = DecayBeta, bool screen = false);

  void ErrorLog(int iFlag = -1);

  inline void SetFileName(const std::string Name) { inputFileName = Name; }
  inline void SetVerbose(bool iSet = true) { isVerbose = iSet; }
  inline void SetProbabilityCulmulative(bool iSel = true) { isCulmulative = iSel; }

  inline void SetName(const std::string Name) { TargetName = Name; }
  inline void SetCharge(double Z) { TargetCharge = Z; }
  inline void SetDecayType(int iType) { TargetDecayType = iType; }
  inline void SetNeutrinoMass(double Mass) { MassNu = Mass; }
  inline void SetLifeTime(double Tau) { TargetDecayTime = Tau; }  // half-life in ns
  inline void SetScreening(bool iSet) { useScreening = iSet; }

  inline int GetDecayType() { return TargetDecayType; }
  inline int GetNBranches() { return NumberOfBranches; }
  inline int GetNGenerated() { return nGenerated; }

  inline const std::string GetName() { return TargetName; }
  inline const std::string GetFileName() { return inputFileName; }

  inline double GetLifeTime() { return TargetDecayTime; }
  inline bool GetScreening() { return useScreening; }
  // Mass and charge of the daughter nucleus. As in the data file, the charge is
  // negative for positron emission and electron capture.
  inline double GetTargetMass() { return TargetMass; }
  inline double GetCharge() { return TargetCharge; }
  // Mass and charge (always positive) of the decaying nucleus.
  double GetParentMass();
  double GetParentCharge();
  inline double GetNeutrinoMass() { return MassNu; }
  inline double GetEventTime() { return nTime; }

 private:
  static void ThrowParsingException(std::string filename, std::string decayName);

  // Sample a kinetic energy from the beta spectrum of a branch.
  double SampleBetaEnergy(int iBranch);

  bool isVerbose;
  bool isCulmulative;
  bool useScreening;

  std::string TargetName;
  std::string inputFileName;

  int NumberOfBranches;
  std::map<size_t, int> ParticleSpin;
  std::map<size_t, double> ParticleEndPoint;
  std::map<size_t, double> ParticleBranch;

  std::map<size_t, std::vector<double>> ShapeCorrection;
  std::map<size_t, std::vector<double>> SpectrumCDF;  // tabulated on first use

  std::map<size_t, int> NumberOfParticles;
  std::map<size_t, std::map<size_t, int>> ParticleID;
  std::map<size_t, std::map<size_t, double>> ParticleEnergy;

  double TargetMass;
  double TargetCharge;
  double MassNu;
  double TargetDecayTime;
  int TargetDecayType;

  int nGenerated;
  std::map<size_t, int> IDn;
  std::map<size_t, double> En;
  double nTime;
};

}  // namespace RAT

#endif  // __RAT_BetaFunction__
