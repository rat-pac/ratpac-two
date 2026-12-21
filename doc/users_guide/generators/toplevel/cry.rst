CRY cosmic-ray showers
''''''''''''''''''''''
::

    /generator/add cry POSITION

Creates a cosmic-ray shower generator using `CRY
<https://nuclear.llnl.gov/simulation/>`_ (only available when RAT is built with
CRY, and the ``CRYDATA`` environment variable must point to CRY's data
directory). The position generator places the centre of CRY's square shower
plane, once per shower; particle positions within the plane are added on top.
For example, to centre the plane 10 m above the origin::

    /generator/add cry point
    /generator/pos/set 0 0 10000

There is no time generator. The time between showers is taken from CRY's own
cosmic-ray rate, so event spacing, pileup with ``/generator/event_window`` and
the event UTC all follow the physical rate; ``/generator/rate`` is ignored.
Showers are spaced by CRY's shower time, which also sets the event UTC. Each
shower's first particle is placed at the shower's time (t = 0 in the event it
starts), and the other particles keep their arrival times relative to it.

CRY's rate is the rate of showers through one plane of side ``subboxLength``.
Moving the plane centre around with a random position generator does not
increase the rate, so use ``point`` (or a small region) for physical rates.

The generator is configured with the ``CRY`` ratdb table at
``ratdb/CRY.ratdb``:

=====================  ===================
**Name**               **Description**
=====================  ===================
``returnNeutrons``     Return neutrons (also ``returnProtons``,
                       ``returnGammas``, ``returnElectrons``, ``returnMuons``,
                       ``returnPions``).
``nParticlesMin``      Minimum number of particles per shower.
``nParticlesMax``      Maximum number of particles per shower.
``altitude``           Altitude in meters: 0, 2100 or 11300.
``latitude``           Latitude in degrees, -90 to 90.
``date``               Date as ``month-day-year``, which sets the solar-cycle
                       modulation of the flux.
``subboxLength``       Side of the square shower plane in meters: 1, 3, 10,
                       30, 100 or 300.
=====================  ===================

The generator is also avaialble as a vertex generation in combo form, using
``/generator/add combo cry:POSITION[:TIME]`` Each shower's first particle is
placed at the vertex time, but as for any vertex generator, the time between
showers and the event UTC come from the RAT time generator rather than from
CRY. If unspecified, this is 1GHz. Prefer the top-level ``cry`` generator.
