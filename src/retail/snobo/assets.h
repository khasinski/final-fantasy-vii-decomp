#ifndef RETAIL_SNOW_ASSETS_H
#define RETAIL_SNOW_ASSETS_H

// The file with the content of a variable, extracted from the disc. See configs/retail/assets.txt.
#ifdef SNOW_SECOND_COURSE
#define SNOW_ASSET(name) <snobo2/name.inc>
#else
#define SNOW_ASSET(name) <snobo/name.inc>
#endif

#endif
