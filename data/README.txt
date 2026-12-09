TSPLIB fixtures

Source: https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/
Problems: tsp/a280.tsp.gz and tsp/ch130.tsp.gz
Reference tours: tsp/a280.opt.tour.gz and tsp/ch130.opt.tour.gz
Published scores: tsp/TSP-BEST.html

TspKit currently imports TSP/EUC_2D coordinates with dimension at least four.
It uses unrounded Euclidean distances, unlike TSPLIB's rounded edge metric.
Including the closing edge, the supplied reference tours score:

           TspKit unrounded cost    TSPLIB rounded reference optimum
  a280     2586.7696475631597        2579
  ch130    6110.860949680391          6110

The supplied tours are feasible references, not proved unrounded optima.
Correctness oracles and bounds must use the same metric as the implementation.
