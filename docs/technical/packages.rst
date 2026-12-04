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
``>=0.2.0 <0.5.0``      every part fits; spaces or commas separate them (``>=0.2.0, <0.5.0``)
(none)                  any version
======================  ====================================================================

- A version in a range is three numbers, each up to nine digits, with an optional leading ``v`` and
  an optional ``-`` or ``+`` suffix (``1.0.0-beta.2``, ``1.0.0+build.7``). The suffix is read and
  ignored. Only spaces and tabs separate the parts. A newline, a no-break space, a sign (``-1.0.0``)
  or any other text makes the range one the rule can't read.
- A version being tested is read by its first three numbers. A leading ``v`` (a tag) and anything
  after the numbers (``0.1.0-beta.19``) are ignored.
- A version that isn't one (``dev``, a checkout, no version at all) fits every range.
- A range the rule can't read (``latest``, ``~1.2.3``, ``1.0.0abc``, an empty part) fits nothing, so an install
  that asks for one fails and says why rather than guessing.
