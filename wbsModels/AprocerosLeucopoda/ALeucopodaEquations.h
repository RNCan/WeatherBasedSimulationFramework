//*****************************************************************************
// File: SBDevelopment.h
//*****************************************************************************
#pragma once

#include <array>
#include <cassert>
#include "ModelBase/EquationTableLookup.h"
#include "Basic/WeatherStation.h"
#include "Basic/DegreeDays.h"

namespace WBSF
{

	
	namespace TZZ//Aproceros leucopoda
	{
		enum TRegion { R_AMERIQUE, R_EUROPE, NB_REGIONS };
		enum TStages{ EGG, LARVA, PREPUPA, PUPA, ADULT, DEAD_ADULT, NB_STAGES = DEAD_ADULT};
		//enum TRDR { σ, NB_RDR_PARAMS }; //relative development parameter
		
		enum TEAS{ I_EOD, I_PREPUPE_AGE, I_BOOST_FACTOR, NB_EAS_PARAMS };//Emerging Adult from Soil (spring)
		enum TEOD{ DOYb, DOYe, μ, ѕ, NCDDb, NCDDe, Τᴴ¹, Τᴴ², σ, NB_EOD_PARAMS};//End Of Diapause (same as adult emergence params)


	}

	
	//*****************************************************************************
	//CAprocerosLeucopodaEquations
	
	class CAprocerosLeucopodaEquations : public CEquationTableLookup
	{
	public:

		static const std::array<double, TZZ::NB_EOD_PARAMS> EOD;//End Of Diapause default parameters
		static const std::array<std::array<double, TZZ::NB_EAS_PARAMS>, TZZ::NB_REGIONS> EAS;//Emerging Adult from Soil (spring) default  parameters
		
		std::array<double, TZZ::NB_EOD_PARAMS> m_EOD;//entering winter diapause  parameters
		std::array<std::array<double, TZZ::NB_EAS_PARAMS>, TZZ::NB_REGIONS> m_EAS;//Emerging Adult from Soil (spring) parameters

		
		CAprocerosLeucopodaEquations(const CRandomGenerator& RG);

		//relative development
		double GetRelativeDevRate(size_t s)const;
		double GetFecondity()const;
		double GetBrood(double Fi, double T, double t, double delta_t)const;
		
		
		
//		void InitAdultEmergenceCDD(const CWeatherYear& weather);
	//	double GenerateAdultEmergingCDD()const;
//		CTRef GenerateAdultEmergingDate()const;
		double GetDayLengthDiapause()const;
		//CTRef ComputeDiapauseEnd(const CWeatherYear& weather)const;
		double GetIntialAge()const;
		CTRef GetEndOfDiapauase(int year)const;
		void ComputeSoilTemperature(const CWeatherYear& weather);


		void InitEOD_NCDD(const CWeatherYear& weather);
		CTRef GenerateEOD()const;

		size_t m_region;
		CDegreeDays m_DDmodel;
		CModelStatVector m_diapause_end_NCDD;
		double m_EOD_DOY_mu;


		int calculerFinDiapauseDOY(double tempMinJanvier)const;

		CModelStatVector m_Tsoil;
	protected:

		virtual double ComputeDailyDevlopmentRate(size_t e, double T)const override;
		virtual double ComputeDailySurvivalRate(size_t e, double T)const override;
		virtual double ComputeOvipositionRatio(double T)const;
	};

}