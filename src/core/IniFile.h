#ifndef __GTA_INIFILE_H__
#define __GTA_INIFILE_H__

#define DEFAULT_MAX_NUMBER_OF_PEDS 25.0f
#define DEFAULT_MAX_NUMBER_OF_PEDS_INTERIOR 40.0f
#define TRAFFIC_MULTIPLIER 1.5f	// cars driving around, on top of the Car Density setting
#define DEFAULT_MAX_NUMBER_OF_CARS (12.0f * TRAFFIC_MULTIPLIER)

class CIniFile
{
public:
	static void LoadIniFile();

	static float PedNumberMultiplier;
	static float CarNumberMultiplier;
};

#endif // __GTA_INIFILE_H__
