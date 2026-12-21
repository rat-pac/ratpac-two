decaychain
''''''''''
::

    /generator/add decaychain ISOTOPE:POSITION[:TIME[:START[:SCREEN]]]

Creates a new decaychain generator using the position, and time generators
described below.  If TIME is left out, the "poisson" time generator is used.

The ISOTOPE parameter can be any chain or element found in the file
ratdb/beta_decays.dat.  If there is a chain with this name, the whole chain is
simulated.  Otherwise only the beta decay (or positron emission) of that isotope
is simulated.  The optional START parameter changes this:

========== ==================================================================
START      Simulated decays
========== ==================================================================
midchain   The first chain that contains ISOTOPE, starting from ISOTOPE. Only
           works for isotopes that have a branching ratio of 1 in the chain.
alpha      Only the alpha decay of ISOTOPE
gamma      Only the electron capture or isomeric transition of ISOTOPE
========== ==================================================================

If SCREEN is set to "screen", an atomic screening correction is applied to the
spectra of beta minus decays.  It is off by default.  START may be left empty::

    /generator/add decaychain 222Rn:fill
    /generator/add decaychain 214Pb:fill:poisson:midchain
    /generator/add decaychain 210Po:fill:poisson:alpha
    /generator/add decaychain 210Bi:fill:poisson::screen

The alpha, beta, and gamma particles and conversion electrons emitted by the
radioactive decay chain will be included in the event, with times and kinetic
energies randomly generated according to the physics of the decay.  The times
are relative to the first decay, which happens at the time of the event.  The
decaying isotopes are stored as the parent particles of the event.

All decays of a chain are part of the same event, no matter how far apart they
are.  For long-lived isotopes this can be many years, and only decays that are
close to the first one will be seen by the DAQ processors.  Times are stored in
double precision, which can not resolve short coincidences late in a chain that
starts with a long-lived isotope.  To simulate e.g. the 214Bi-214Po coincidence,
start from 222Rn or later rather than from 238U.

The format of beta_decays.dat is described in the file itself.  Note that all
half-lives are in nanoseconds.  To use another file, set decay_data in the
DECAY_CHAIN table.  Relative paths are looked up in $RATDecayDataDir if it is
set, and in $RATSHARE/ratdb otherwise.
