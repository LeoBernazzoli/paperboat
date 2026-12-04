Packages
========

A Paperboat package is the one thing you install: a folder or repository with a
``paperboat-package.toml`` that lists add-ons, each for whichever app or runtime handles its kind (a
Simplicial toolkit, a Julia package, a Modelica library, …). The design is pb#252. This page grows with
each phase, and describes only what has shipped.

The version rule
----------------

Every version range in Paperboat is read by one rule: package dependencies, add-on ``host`` ranges,
and the toolkits a ``.pss`` file needs (Simplicial's toolkit check, simplicial#237, which the rule
started from). The CLI (``paperboat/version.hpp``) and the Launcher and TUI (``@paperboat/client``'s
``fits``) implement it the same way. ``tests/data/fits.json`` holds the cases both must pass, so a new
case goes there.

======================  ====================================================================
Range                   Fits
======================  ====================================================================
``^1.2.3``              1.2.3 or newer with the same major. ``^0.3.1`` takes 0.9.0: 0.x is
                        not locked to its minor, unlike npm's caret
``>=1.2.3``             1.2.3 or newer, any major
``<=1.2.3``             1.2.3 or older
``<1.2.3``              older than 1.2.3
``1.2.3``               exactly 1.2.3 (``=1.2.3`` too)
``*``                   any version
``>=0.2.0, <0.5.0``     every part joined by commas fits
(none)                  any version
======================  ====================================================================

- A version is read by its first three numbers. A leading ``v`` (a tag) and anything after the
  numbers (``0.1.0-beta.19``) are ignored.
- A version that isn't one (``dev``, a checkout, no version at all) fits every range.
- A range the rule can't read (``latest``, ``~1.2.3``, an empty part) fits nothing, so an install
  that asks for one fails and says why rather than guessing.
