//*****************************************************************************
// File: AprocerosLeucopodaEquations.h
//
// Class: CAprocerosLeucopodaEquations
//          
//
// Description: 
//				stage development rates, relative development rates
//				stage development rates use optimization table lookup
//
//*****************************************************************************
// 2026-10-02   Rémi Saint-Amant    new calibration
// 2020-08-25   Rémi Saint-Amant    Creation 
//*****************************************************************************

#include "Basic/DoubleSineNDD.h"
#include "ModelBase/DevRateEquation.h"
#include "ModelBase/SurvivalEquation.h"
#include "ModelBase/ModelDistribution.h"
#include "ALeucopodaEquations.h"


using namespace WBSF;
using namespace WBSF::HOURLY_DATA;
using namespace std;

namespace WBSF
{

	using namespace TZZ;

//Loop = 4, Iteration = 1, Cycle = 1
//N = 24337	T = 8.92531	F = 31099.14385
//NbVal = 153	Bias = -0.34142	MAE = 8.36677	RMSE = 14.25701	CD = 0.83359	R² = 0.83816
//b1 = 27.03863 {  24.97421, 30.33273}	VM = { 0.25298,   1.20465 }
//b2 = 79.22032 {  79.12972, 79.29428}	VM = { 0.01059,   0.06101 }
//b3 = -1260.04212 {-1269.46427, -1258.87844}	VM = { 0.64989,   1.76914 }
//b4 = 80.64471 {  79.02681, 81.65766}	VM = { 0.14694,   0.53333 }
//b6 = 74.07786 {  72.80009, 76.23685}	VM = { 0.49190,   1.43470 }
//b7 = -13.09881 { -13.21576, -13.07845}	VM = { 0.00502,   0.01787 }
//b8 = 1.94457 {   1.85989, 2.10490}	VM = { 0.01157,   0.04409 }
//b9 = 0.28683 {   0.24527, 0.31487}	VM = { 0.00878,   0.02927 }
//b10 = 1.19471 {   1.19469, 1.19472}	VM = { 0.00000,   0.00001 }

//Loop = 2, Iteration = 1, Cycle = 1
//N = 9321	T = 25.00000	F = 41537.57998
//NbVal = 169	Bias = -1.35350	MAE = 9.33126	RMSE = 15.67752	CD = 0.79321	R² = 0.80291
//b1 = 75.21656 {  75.18123, 75.24272}	VM = { 0.00364,   0.00729 }
//b2 = 102.71526 { 102.71526, 103.06220}	VM = { 0.01654,   0.05557 }
//b3 = -501.17812 {-501.38207, -495.54053}	VM = { 0.38274,   0.81651 }
//b4 = 442.29977 { 440.74715, 443.27298}	VM = { 0.17877,   0.55618 }
//b6 = 90.61929 {  89.01008, 92.10046}	VM = { 0.69727,   1.23958 }
//b7 = -11.48399 { -11.54134, -11.46242}	VM = { 0.00350,   0.00933 }
//b8 = 21.67363 {   0.32766, 39.84761}	VM = { 16.87500,  40.00000 }
//b9 = 0.30704 {   0.28713, 0.32078}	VM = { 0.00529,   0.01176 }
//b10 = 1.17682 {   1.17680, 1.17684}	VM = { 0.00001,   0.00002 }


//Loop = 009	T = 750.84686	F = 9452.13192	F *= [0.00000, 798.31840, 3536.22932, 3536.22932]
//NbVal = 72	Bias = -0.24854	MAE = 7.45938	RMSE = 11.45773	CD = 0.90422	R² = 0.90432
//b1 = 87.70690 {  85.68250, 89.92816}	VM = { 0.64621,   1.45396 }
//b4 = 0.51260 {   0.51203, 0.51302}	VM = { 0.00016,   0.00044 }
//b10 = 1.35681 {   1.35676, 1.35685}	VM = { 0.00001,   0.00004 }


	//const std::array<double, NB_EOD_PARAMS> CAprocerosLeucopodaEquations::EOD = { 27, 79, -1260.0, 80.64, 1, 74, -13.1, 1.9, 0.287 };//logistic distribution
	//const std::array<double, NB_EAS_PARAMS> CAprocerosLeucopodaEquations::EAS = { 1.195 };//
	
	//const std::array<double, NB_EOD_PARAMS> CAprocerosLeucopodaEquations::EOD = { 75.2, 102.7, -501.1, 442.3, 1, 91, -11.5, 21.7, 0.307 };//logistic distribution
	//const std::array<double, NB_EAS_PARAMS> CAprocerosLeucopodaEquations::EAS = { 1.177 };//const std::array<double, NB_EOD_PARAMS> CAprocerosLeucopodaEquations::EOD = { 75.2, 102.7, -501.1, 442.3, 1, 91, -11.5, 21.7, 0.307 };//logistic distribution

	const std::array<double, NB_EOD_PARAMS> CAprocerosLeucopodaEquations::EOD = { 75.0, 0, 0, 0.1, 0, 0, 0, 0, 0 };
	//const std::array<double, NB_EAS_PARAMS> CAprocerosLeucopodaEquations::EAS = { 1.21 };//

	const std::array<std::array<double, NB_EAS_PARAMS>, NB_REGIONS> CAprocerosLeucopodaEquations::EAS = 
	{ {
		{80, 0.00, 1.125 },
		{80, 0.00, 1.25 }
	} };//


	CAprocerosLeucopodaEquations::CAprocerosLeucopodaEquations(const CRandomGenerator& RG) :
		CEquationTableLookup(RG, TZZ::NB_STAGES, -20, 40, 0.25)
	{

		m_EOD = EOD;
		m_EAS = EAS;

		m_region = R_AMERIQUE;
	}



	//Daily development rate
	double CAprocerosLeucopodaEquations::ComputeDailyDevlopmentRate(size_t e, double T)const
	{
		ASSERT(e < NB_STAGES);

		static const array<CDevRateEquation::TDevRateEquation, TZZ::NB_STAGES> D_EQ =
		{
			//Non-linear
			CDevRateEquation::Regniere_2012,//Egg		
			CDevRateEquation::Regniere_2012,//Larva		
			CDevRateEquation::Regniere_2012,//Prepupa	
			CDevRateEquation::Regniere_2012,//Pupa		
			CDevRateEquation::Regniere_2012,//Adult longevity
		};

		static const array< vector<double>, TZZ::NB_STAGES>  D_PARAMETERS =
		{ {
				//psi  , k    , Tb , Tm ,deltab, deltam
				{0.0573,0.0897,10.0,35.6,0.0537,0.5933},//Egg
				{0.0124,0.0891,-0.8,49.6,42.261,9.2588},//Larval
				{0.1570,0.0907,9.90,30.3,0.0577,0.5637},//PrePupae
				{0.0805,0.1000,10.0,33.3,0.0497,0.5042},//Pupae
				{0.0526,0.0771,1.70,83.4,0.0302,1.3589},//Adult longevity
		} };

		//static const array<CDevRateEquation::TDevRateEquation, TZZ::NB_STAGES> D_EQ =
		//{
		//	//Non-linear
		//	CDevRateEquation::Analytis_1977,//Egg		
		//	CDevRateEquation::Analytis_1977,//Larva		
		//	CDevRateEquation::Analytis_1977,//Prepupa	
		//	CDevRateEquation::Analytis_1977,//Pupa		
		//	CDevRateEquation::Analytis_1977,//Adult longevity
		//};

		//static const array< vector<double>, TZZ::NB_STAGES>  D_PARAMETERS =
		//{ {
		//		
		//		{3e-04, 1.991, 0.0011, -1.8, 41.9   },//Egg
		//		{2e-04, 1.8146, 0.0014, -2.5, 37.2  },//Larval
		//		{0.0018, 1.7775, 0.0011, -0.7, 31.5 },//PrePupae
		//		{5e-04, 2.001, 0.001, -1.4, 39.1    },//Pupae
		//		{0.0032, 1.3977, 0.0024, -0.4, 87   },//Adult longevity
		//} };


		//model was adjusted to Quebec observation 2021-2022. 
		//3 factors can explain this difference between European an North America 
		//1- Insects adaptation for North America climate
		//2- Host effect
		//3- Bias caused by laboratory rearing
		//4- Overheating by the sun?
		//static const double BOOST_FACTOR = 1.225;
		
		//double boost_factor = m_EAS[I_BOOST_FACTOR];


		assert(e < NB_STAGES);
		double r = max(0.0, CDevRateEquation::GetRate(D_EQ[e], D_PARAMETERS[e], T)) * m_EAS[m_region][I_BOOST_FACTOR];

		return r;
	}

	double CAprocerosLeucopodaEquations::GetIntialAge()const
	{
		return PREPUPA + m_EAS[m_region][I_PREPUPE_AGE];
	}

	CTRef CAprocerosLeucopodaEquations::GetEndOfDiapauase(int year)const
	{
		return CTRef(year, JANUARY, DAY_01) + int(m_EAS[m_region][I_EOD] - 1);
	}
	
	

	//*****************************************************************************
	//CSBRelativeDevRate : compute individual relative development rate 


	double CAprocerosLeucopodaEquations::GetRelativeDevRate(size_t s)const
	{
		
		static const array<double, NB_STAGES> SIGMA =
		{
			//Relative development Time (individual variation): sigma
			0.1140,//Egg
			0.1675,//Larval
			0.2174,//PrePupae
			0.1291,//Pupae
			0.2540 //Adult
			//0.1282,
			//0.1679,
			//0.2195,
			//0.1374,
			//0.2540
		};

		CModelDistribution RDR_dist(CModelDistribution::LOG_NORMAL, -WBSF::Square(SIGMA[s]) / 2.0, SIGMA[s]);
		double RDR = RDR_dist.get_quantile(m_randomGenerator.Rand(0.005, 0.995));

		return RDR;
	}
	//*****************************************************************************
	//survival


	double CAprocerosLeucopodaEquations::ComputeDailySurvivalRate(size_t e, double T)const
	{
		static const array < CSurvivalEquation::TSurvivalEquation, TZZ::NB_STAGES> S_EQ =
		{
			CSurvivalEquation::Survival_12,//egg
			CSurvivalEquation::Survival_12,//Larva
			CSurvivalEquation::Survival_12,//Prepupa
			CSurvivalEquation::Survival_12,//Pupa
			CSurvivalEquation::Constant	   //Adult longevity
		};

		static const array<vector<double>, TZZ::NB_STAGES> S_PARAMETERS =
		{{
			{12.880,25.0426,32.4763,8.1437},//egg
			{11.134,33.0543,77.9288,10.129},//Larva
			{8.0865,30.0559,201.657,3.2802},//Prepupa
			{7.4876,31.6510,999.905,2.0670},//Pupa
			{1,0,0,0}//Adult longevity
		}};


		ASSERT(e < NB_STAGES);

		double s = (e < ADULT) ? max(0.0, min(1.0, CSurvivalEquation::GetSurvival(S_EQ[e], S_PARAMETERS[e], T))) : 1;
		_ASSERTE(!_isnan(s) && _finite(s) && s >= 0 && s <= 1);

		return s;
	}



	//*****************************************************************************
	//
	/*void CAprocerosLeucopodaEquations::InitAdultEmergenceCDD(const CWeatherYear& weather)
	{
		static const CDegreeDays::TDailyMethod DD_METHOD = CDegreeDays::DOUBLE_SINE;

		m_DDmodel = CDegreeDays(DD_METHOD, m_EAS[Τᴴ¹], m_EAS[Τᴴ²]);
		m_DDmodel.GetCDD(m_EAS[Tᴼ], weather, m_CDD);
	}

	double CAprocerosLeucopodaEquations::GenerateAdultEmergingCDD()const
	{
		
		CModelDistribution emerging_dist(CModelDistribution::LOGISTIC, m_EAS[μ], m_EAS[ѕ]);
		
		double CDD = emerging_dist.get_quantile(m_randomGenerator.Rand(0.005, 0.995));
		while (CDD < 0 || CDD>15000)
			CDD = emerging_dist.get_quantile(m_randomGenerator.Rand(0.005, 0.995));


		return CDD;
	}*/

	//CTRef CAprocerosLeucopodaEquations::GenerateAdultEmergingDate()const
	//{
	//	CTRef TRef = m_CDD.GetLastTRef();
	//	
	//	double adult_emerging_CDD = GenerateAdultEmergingCDD();

	//	// Generate by AI: quick search on CDD
	//	auto it = std::lower_bound(m_CDD.begin(), m_CDD.end(), adult_emerging_CDD,
	//		[](const CModelStat& CDDmodel, double value) 
	//		{
	//			return CDDmodel[CDegreeDays::S_DD] < value;
	//		});
	//
	//	if(it != m_CDD.end())
	//		TRef = m_CDD.GetFirstTRef() + long(std::distance(m_CDD.begin(), it));
	//	
	//	return TRef;
	//}

	void CAprocerosLeucopodaEquations::InitEOD_NCDD(const CWeatherYear& weather)
	{
		static const CDegreeDays::TDailyMethod DD_METHOD = CDegreeDays::DOUBLE_SINE;

		//m_DDmodel = CDegreeDays(DD_METHOD, m_EAS[Τᴴ¹], m_EAS[Τᴴ²]);

		
		//m_DDmodel.GetCDD(m_EAS[Tᴼ], weather, m_CDD);


		int year = weather.GetTRef().GetYear();
		CTPeriod p(year, JANUARY, DAY_01, year, DECEMBER, DAY_31);
		m_diapause_end_NCDD.Init(p, 1, 0);



		CJDayRef begin(year, m_EOD[NCDDb] - 1);//-1: convert base 1 into base 0
		CJDayRef end(year, m_EOD[NCDDe] - 1);//-1: convert base 1 into base 0

		double NCDD = 0;
		for (CTRef TRef = p.Begin(); TRef <= p.End(); TRef++)
		{
			if (TRef >= begin && TRef <= end)
			{
				const CWeatherDay& wday = weather.GetDay(TRef);
				double NDD1 = double_sine_negative_degree_days(wday[H_TMIN], wday[H_TMAX], wday.GetNextI< CWeatherDay>()[H_TMIN], m_EOD[Τᴴ¹], m_EOD[Τᴴ²]);
				NCDD += NDD1;
			}


			assert(NCDD <= 0);
			m_diapause_end_NCDD[TRef][0] = NCDD;
		}

		double CDF = CModelDistribution::get_cdf(NCDD, CModelDistribution::LOGISTIC, m_EOD[μ], m_EOD[ѕ]);
		m_EOD_DOY_mu = (m_EOD[DOYb] - 1) + (m_EOD[DOYe] - m_EOD[DOYb]) * CDF;
	}

	
	CTRef CAprocerosLeucopodaEquations::GenerateEOD()const
	{
		CModelDistribution dist(CModelDistribution::LOG_NORMAL, - WBSF::Square(m_EOD[σ]) / 2.0, m_EOD[σ]);
		double EOD_DOY_s = dist.get_quantile(m_randomGenerator.Rand(0.005, 0.995));

		int year = m_diapause_end_NCDD.GetFirstTRef().GetYear();
		return CJDayRef(year, int(Round(m_EOD_DOY_mu + EOD_DOY_s)));
	}


	//****************************************************************************
	//

	//return individual fecundity [eggs]
	double CAprocerosLeucopodaEquations::GetFecondity()const
	{
		//After Papp 2017
		//28.2259016393443
		static const double Fo = 37;
		static const double SIGMA = 0.545;

		CModelDistribution F_dist(CModelDistribution::LOG_NORMAL, log(Fo)-WBSF::Square(SIGMA) / 2.0, SIGMA);
		double f = F_dist.get_quantile(m_randomGenerator.Rand(0.005, 0.995));
		while (f < 2 || f>100)
			f = F_dist.get_quantile(m_randomGenerator.Rand(0.005, 0.995));

		return f;
	}

	double CAprocerosLeucopodaEquations::ComputeOvipositionRatio(double T)const
	{
		//static const TDevRateEquation F_EQ = CDevRateEquation::Lamb_1992;//lambda		
		//
		////parameters
		////											    psi  ,  To ,deltaT1, deltaT2
		//static const vector<double> F_PARAMETERS = { { 0.6871, 14.6, 1.4688, 5.2385 } };

		
		
		//Pparameters lambda
		static const TDevRateEquation F_EQ = CDevRateEquation::Room_1986;
		//                                              psi,     k1  ,  k2  ,  To ,  Fto 
		static const vector<double> F_PARAMETERS = { { 0.6946, 0.2451, 0.018, 14.5, 13.3033} };

		double lambda = max(0.0, CDevRateEquation::GetRate(F_EQ, F_PARAMETERS, T));
		_ASSERTE(!_isnan(lambda) && _finite(lambda));

		return lambda;

	}
	
	double CAprocerosLeucopodaEquations::GetBrood(double Fi, double T, double t, double delta_t)const
	{
		static const double to = 0.0;

		double broods = 0;
		if (t >= to)
		{
			double lambda = GetOvipositionRatio(T);
			broods = round(Fi * (exp(-lambda * (t - to)) - exp(-lambda * ((t - to + delta_t)))));
		}

		return broods;

	}


	double CAprocerosLeucopodaEquations::GetDayLengthDiapause()const
	{
		CModelDistribution DL_dist(CModelDistribution::NORMAL, 13.5, 0.5);
		double dl = DL_dist.get_quantile(m_randomGenerator.Rand(0.01, 0.99));
		
		return dl;
	}

	// Fonction qui estime le jour de l'année (DOY) de la fin de la diapause
	int CAprocerosLeucopodaEquations::calculerFinDiapauseDOY(double tempMinJanvier)const
	{
		// Paramètres empiriques du modèle (Exemple : DOY = 60 + 5 * TempMin)
		// À ajuster selon vos données biologiques réelles
		

		// Calcul de la valeur théorique
		double doyTheorique = m_EOD[DOYe] + (m_EOD[Τᴴ¹] * tempMinJanvier);

		// Arrondi à l'entier le plus proche
		int doy = static_cast<int>(doyTheorique + 0.5);

		// Contrainte : Forcer la valeur entre 1 et 120
		doy = std::max(0, std::min(120, doy));

		return doy;
	}


	//Tair: mean air temperature of actual day [°C]
		//Tsoil: soil temperature of last day [°C]
		//LAI: Leaf area index [m²/m²]
		//Litter: Ground litter as LAI equivalent [m²/m²]
		//z:	soil depth [m]
		// p: time lapse [second]
		//return soil temperature [°C]
		//Note that the initial value of soil temperature is calculated by multiplying DRz by air
		//temperature of the first Julian day and LAI equivalent of above ground litter is assumed as a half of the maximum LAI.
		//the first time, Tsoil must be 0.
	double GetDeltaSoilTemperature(double z, double F, double litter)
	{
		//LAI ant litter is equal to 0

		static const double Ks = 0.005;//soil thermal diffusivity [cm²/s]. possible range  [0.001, 0.01]
		static const double p = 24.0 * 60.0 * 60.0; //[s]
		static const double k = 0.45;//extinction coefficient

		return exp(-F * z * sqrt(PI / (Ks * p))) * exp(-k * litter);//range from [0.93, 0.97]
	}


	double GetTairAtSurface(const CWeatherDay& weather, size_t h, double Fo)
	{
		assert(weather[H_SNDH].IsInit());

		static const double Fs = 0.71;//[cm¯¹], 
		double Tair = -999;
		if (h == NOT_INIT)
		{
			double overheat = 0;
			if (weather[H_TAIR][MEAN] > 10)
				overheat = weather[H_TRNG2][MEAN] * Fo;

			Tair = weather[H_TAIR][MEAN] + overheat;
			Tair *= exp(-Fs * weather[H_SNDH][MEAN]);//take effect of snow
		}
		else
		{
			double overheat = 0;
			if (weather[h][H_TAIR] > 10)
				overheat = weather[H_TRNG2][MEAN] * Fo;

			Tair = weather[h][H_TAIR] + overheat;
			Tair *= exp(-Fs * weather[H_SNDH][MEAN]);//take effect of snow
		}

		assert(!_isnan(Tair));
		return Tair;
	}

	void GetSoilTemperature(CModelStatVector& Tsoil_output, const CWeatherYear& weather, double z, double litter)
	{
		CTPeriod p = weather.GetEntireTPeriod();
		Tsoil_output.Init(p, 1, 0);


		//correction factor
		double F = max(0.0, min(8.0, 11.8 * pow(z, -0.740)));

		//overheating factor in function of depth
		double Fo = max(0.0, min(0.3, 0.212 * pow(z, -0.224)));
		double delta = GetDeltaSoilTemperature(z, F, litter);//daily change

		const CWeatherYear& prev_weather = weather.HavePrevious() ? weather.GetPrevious() :weather;
		
		double Tsoil = 0;
		//pre init simulation with January of the first year
		//for (size_t d = 0; d < weather[size_t(0)][DECEMBER].size(); d++)
		
		for (size_t d = 0; d < prev_weather[DECEMBER].size(); d++)
		{
			//double Tair = GetTairAtSurface(weather[size_t(0)][DECEMBER][d], NOT_INIT, Fo);
			double Tair = GetTairAtSurface(prev_weather[DECEMBER][d], NOT_INIT, Fo);
			Tsoil += (Tair - Tsoil) * delta;
		}

		//for (size_t y = 0; y < weather.size(); y++)
		{
			for (size_t m = 0; m < weather.size(); m++)
			{
				for (size_t d = 0; d < weather[m].size(); d++)
				{
					for (size_t h = 0; h < weather[m][d].size(); h++)
					{
						//weather.GetHour();

						CTRef ref = weather[m][d][h].GetTRef();// .as(CTM(CTM::DAILY));

						double Tair = GetTairAtSurface(weather[m][d], h, Fo);
						Tsoil += (Tair - Tsoil) * delta / 24.0;
						assert(!_isnan(Tsoil));

						Tsoil_output[ref][0] = Tsoil;
					}
				}
			}
		}

		
	}

	void CAprocerosLeucopodaEquations::ComputeSoilTemperature(const CWeatherYear& weather)
	{
		GetSoilTemperature(m_Tsoil, weather, 10, 0);
	}
}

