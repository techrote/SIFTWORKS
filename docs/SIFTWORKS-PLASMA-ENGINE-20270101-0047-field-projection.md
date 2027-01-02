# Engine checkpoint — 2027-01-01 00:47 UTC

Stage H/I: the chamber panel now displays the actual direction-binned column inputs that the existing virtual section model consumes. A stacked strip graph preserves left/normal/right contributions, with authored measurement windows and an unassigned gap total. Console `field-projection` prints the same values and separate actual accepted cell counts. No new physics, process settings, recipe or calibration. The graph is a model-input weight display, not actual measured arrivals or film/removal prediction. No save schema changes.

The native witness checks sums against the model disk and independently projected columns, gapped windows, exact nonmutation, and a dark control, and renders the scrolled GDI panel offscreen. These are bounded virtual model/readout checks, not machine control or user interactive qualification.
