//*****************************************************************************
//*****************************************************************************
// Class: CAprocerosLeucopoda
//          
//
// Description: the CAprocerosLeucopoda represents a group of TZZ insect. scale by m_ScaleFactor
//*****************************************************************************
// 2026-05-06	Rémi Saint-Amant    New attrition computation
//									Clean up
// 2022-03-20	Rémi Saint-Amant    Bug correction in emergence
// 2020-10-17   Rémi Saint-Amant    Creation
//*****************************************************************************


#include <boost/math/distributions/weibull.hpp>
#include <boost/math/distributions/logistic.hpp>


#include "ALeucopodaEquations.h"
#include "ALeucopoda.h"




using namespace std;
using namespace WBSF::HOURLY_DATA;
using namespace WBSF::TZZ;


namespace WBSF
{

	//class COverheat2: public COverheat
	//{
	//public:

	//	COverheat2(double overheat = 1)
	//	{
	//		m_overheat = overheat;
	//	}
	//	
	//	virtual double GetTmax(const CWeatherDay& weather)const;

	//protected:

	//	double m_overheat;
	//};

	//double COverheat2::GetTmax(const CWeatherDay& weather)const
	//{
	//	if (m_overheat == 1)//by optimization, avoid compute statistic
	//		return weather[H_TMAX][MEAN];

	//	return weather[H_TNTX][MEAN] + weather[H_TRNG2][MEAN]/2 * m_overheat;
	//}
	//*********************************************************************************
	//CAprocerosLeucopoda class

	
	//*****************************************************************************
	// Object creator
	//
	// Input: See CIndividual creator
	//
	// Note: m_RDR (relative Development Rate)  member is init with random values.
	//*****************************************************************************
	CAprocerosLeucopoda::CAprocerosLeucopoda(CHost* pHost, CTRef creationDate, double age, TSex sex, bool bFertil, size_t generation, double scaleFactor) :
		CIndividual(pHost, creationDate, age, sex, bFertil, generation, scaleFactor)
	{
		//reset creation date
		int year = creationDate.GetYear();
		
		if (age == PREPUPA)
		{
			m_age = GetEquations().GetIntialAge();
			m_end_of_diapause = GetEquations().GetEndOfDiapauase(year);

			//double tempMinJanvier = GetStand()->GetModel()->m_weather[year][JANUARY].GetStat(H_TMIN)[MEAN];
			//m_end_of_diapause = CTRef(year, JANUARY, DAY_01) + GetEquations().calculerFinDiapauseDOY(tempMinJanvier);
		}


		m_bDiapause = false;// age == PUPA;
		m_dl_diapause = GetEquations().GetDayLengthDiapause();


		for (size_t s = 0; s < NB_STAGES; s++)
			m_RDR[s] = GetEquations().GetRelativeDevRate(s);

		
		m_Fi = GetEquations().GetFecondity();
		m_bDeadByAttrition = false;
	}

	CTRef CAprocerosLeucopoda::GetCreationDate(int year)const
	{
		CTRef creationDate = CTRef(year, JANUARY, DAY_01);
		return creationDate;
	}

	

	CAprocerosLeucopoda& CAprocerosLeucopoda::operator=(const CAprocerosLeucopoda& in)
	{
		if (&in != this)
		{
			CIndividual::operator=(in);

			
			m_bDiapause = in.m_bDiapause;
			m_dropToGroundDate = in.m_dropToGroundDate;
			m_dl_diapause = in.m_dl_diapause;
			m_bDeadByAttrition = in.m_bDeadByAttrition;

			m_end_of_diapause = GetEquations().GenerateEOD();

			for (size_t s = 0; s < NB_STAGES; s++)
				m_RDR[s] = GetEquations().GetRelativeDevRate(s);
			
			m_Fi = GetEquations().GetFecondity();;
		}

		return *this;
	}

	//destructor
	CAprocerosLeucopoda::~CAprocerosLeucopoda(void)
	{}




	void CAprocerosLeucopoda::OnNewDay(const CWeatherDay& weather)
	{
		CIndividual::OnNewDay(weather);
	}

	//*****************************************************************************
	// Develops all stages for one time step
	// Input:	weather: weather of the hour
	//			timeStep: timeStep [h]
	//*****************************************************************************
	void CAprocerosLeucopoda::Live(double T, size_t timeStep)
	{
		assert(IsAlive());
		assert(m_status == HEALTHY);

		//COverheat2 overheat(2.0);


		CTZZHost* pHost = GetHost();
		CTZZStand* pStand = GetStand();

		double nb_steps = (24.0 / timeStep);
		//size_t h = weather.GetTRef().GetHour();
		size_t s = GetStage();

		//double T = overheat.GetT(weatherD, h);
		//double T = weatherD[h][H_TAIR];

		
		
		//T = AdjustTLab(weather.GetWeatherStation()->m_name, s, weather.GetTRef(), T);

		//double day_length = weatherD.GetLocation().GetDayLength(weather.GetTRef()) / 3600.0;//[h]


		//Daily development rate
		double d_r = GetEquations().GetDailyDevlopmentRate(s, T);
		//Time step development rate
		double st_r = d_r / nb_steps;

		//Relative development rate for this individual
		double rdr = m_RDR[s];

		//Individual time step development rate
		double i_r = st_r*rdr;
		ASSERT(i_r >= 0 && i_r < 1);

		//Adjust age
		m_age += i_r;

		//evaluate attrition once a day
		if (GetStand()->m_bApplyAttrition&&m_generation>0)
		{
			if (IsDeadByAttrition(s, T, i_r))
				m_bDeadByAttrition = true;
		}

		

		//if (!m_adult_emergence.IsInit() && m_age >= ADULT)
			//m_adult_emergence = weatherD.GetTRef().as(CTM::DAILY);
	}




	//*****************************************************************************
	// Develops all stages, including adults
	// Input:	weather: the weather of the day
	//*****************************************************************************
	void CAprocerosLeucopoda::Live(const CWeatherDay& weather)
	{
		CIndividual::Live(weather);

		ASSERT(IsCreated(weather.GetTRef()));

		if (m_end_of_diapause.IsInit() && weather.GetTRef() < m_end_of_diapause)
			return;
		

		size_t nbSteps = GetTimeStep().NbSteps();
		for (size_t step = 0; step < nbSteps&&IsAlive() && m_age < DEAD_ADULT && !m_bDiapause; step++)
		{
			size_t h = step * GetTimeStep();

			double Tair = weather[h][H_TAIR];
			Live(Tair, GetTimeStep());

			//double Tsoil = GetEquations().m_Tsoil[weather[h].GetTRef()][0];
			//bool bSoil = m_generation == 0 && GetStage() < ADULT;
			//Live(bSoil? Tsoil : Tair, GetTimeStep());
			//Live(weather, h, GetTimeStep());

			if (GetStage() == PREPUPA && HasChangedStage() && weather.GetTRef().GetJDay() >= 171)//&& weather.GetTRef().GetJDay() >= 260
			{
				
				if (weather.GetDayLength()/3600 < m_dl_diapause)
				{
					m_dropToGroundDate = weather.GetTRef();
					m_bDiapause = true;
				}
			}
		}

		if (HasChangedStage())
			m_reachDate[GetStage()] = weather.GetTRef();

	}


	void CAprocerosLeucopoda::Brood(const CWeatherDay& weather)
	{
		assert(m_sex == FEMALE);


		if (GetStage() == ADULT)
		{
			//no brood process done

			size_t nb_days = weather.GetTRef() - m_reachDate[ADULT];
			
			double brood = GetEquations().GetBrood(m_Fi, weather[H_TNTX], nb_days, 1);
			//brooding
			m_broods = brood;
			m_totalBroods += brood;

			if (m_bFertil && m_broods > 0)
			{
				ASSERT(m_age >= ADULT);
				CTZZStand* pStand = GetStand(); ASSERT(pStand);

				double gSurvival = pStand->m_generationSurvival;
				double scaleFactor = m_broods * m_scaleFactor*gSurvival;
				CIndividualPtr object = make_shared<CAprocerosLeucopoda>(m_pHost, weather.GetTRef(), EGG, FEMALE, true, m_generation + 1, scaleFactor);
				m_pHost->push_front(object);
			}
		}
	}

	// kills by old age and frost
	// Output:  Individual's state is updated to follow update
	void CAprocerosLeucopoda::Die(const CWeatherDay& weather)
	{
		//attrition mortality. Killed at the end of time step 

		if (m_bDeadByAttrition)
		{
			m_status = DEAD;
			m_death = ATTRITION;
		}
		else if (GetStage() == DEAD_ADULT)
		{
			//Old age
			m_status = DEAD;
			m_death = OLD_AGE;
		}
		else
		{
			size_t s = GetStage();

			static const double COLD_TOLERENCE_T[NB_STAGES] = { 0, 0, 0, 0, 0 };
			
			if (!m_bDiapause && m_generation>1 && weather[H_TMIN][MEAN] < COLD_TOLERENCE_T[s])
			{
				m_status = DEAD;
				m_death = FROZEN;
			}
		}
	}


	//s: stage
	//T: temperature for this time step
	//i_r: Individual time step development rate 
	bool CAprocerosLeucopoda::IsDeadByAttrition(size_t s, double T, double i_r)const
	{
		bool bDeath = false;

		//overall (stage) survival at this temperature
		double S = GetEquations().GetStageSurvival(s, T);

		//time step survival, limit at 1% survival to avoid annihilation
		double i_s = pow(max(0.01,S), i_r);

		//Computes attrition (probability of survival in a given time step, based on development rate)
		if (RandomGenerator().RandUniform() > i_s)
			bDeath = true;

		return bDeath;
	}



	//*****************************************************************************
	// GetStat gather information of this object
	//
	// Input: stat: the statistic object
	// Output: The stat is modified
	//*****************************************************************************
	void CAprocerosLeucopoda::GetStat(CTRef d, CModelStat& stat)
	{
		if (IsCreated(d))
		{
			size_t s = GetStage();
			ASSERT(s <= DEAD_ADULT);

			if ((IsAlive() && !m_bDiapause) || (s == DEAD_ADULT))
				stat[S_EGG + s] += m_scaleFactor;


			if (m_status == DEAD && m_death == ATTRITION)
				stat[S_DEAD_ATTRITION] += m_scaleFactor;

			if (HasChangedStage())
				stat[S_M_EGG + s] += m_scaleFactor;

			//if (s == ADULT)
			//{
			stat[S_BROOD] += m_scaleFactor * m_broods;
			//}

			if(m_bDiapause)
				stat[S_DIAPAUSE] += m_scaleFactor;
			
		}
	}


	void CAprocerosLeucopoda::Pack(const CIndividualPtr& pBug)
	{
		assert(m_sex == pBug->GetSex());

		CAprocerosLeucopoda* in = (CAprocerosLeucopoda*)(pBug.get());
		CIndividual::Pack(pBug);
	}

	double CAprocerosLeucopoda::GetInstar(bool includeLast)const
	{
		return (IsAlive() || m_death == OLD_AGE) ? GetStage() : CBioSIMModelBase::VMISS;
	}

	//*********************************************************************************************************************

	//*********************************************************************************
	//CTZZHost

	CTZZHost::CTZZHost(CStand* pStand) :
		CHost(pStand)
	{
	}


	void CTZZHost::Live(const CWeatherDay& weather)
	{
		CHost::Live(weather);
	}

	void CTZZHost::GetStat(CTRef d, CModelStat& stat, size_t generation)
	{
		CHost::GetStat(d, stat, generation);
	}

	//*************************************************
	//CTZZStand

	





}