#pragma once
#include "CoreMinimal.h"
#include "MetasoundExecutableOperator.h"         // TExecutableOperator class
#include "MetasoundPrimitives.h"                 // ReadRef and WriteRef descriptions for bool, int32, float, and string
#include "MetasoundNodeRegistrationMacro.h"      // METASOUND_LOCTEXT and METASOUND_REGISTER_NODE macros
#include "MetasoundStandardNodesNames.h"         // StandardNodes namespace
#include "MetasoundFacade.h"				     // FNodeFacade class, eliminates the need for a fair amount of boilerplate code
#include "MetasoundParamHelper.h"                // METASOUND_PARAM and METASOUND_GET_PARAM family of macros
#define LOCTEXT_NAMESPACE "MetasoundStandardNodes_MetaSoundPulseGenNode"


namespace Metasound
{
	// Vertex Names - define your node's inputs and outputs here
	namespace PulseGenNodeNames
	{
		METASOUND_PARAM(InputPhase, "Phase", "Phase offset");
		METASOUND_PARAM(InputPeriod, "Period", "Pulse period in seconds");
		METASOUND_PARAM(InputPulseWidth, "Pulse Duty Cycle", "Pulse width / pulse period");
		METASOUND_PARAM(InputRandomizeGain, "Randomize Gain", "If true, the gain of the pulse will be randomized each time it is generated. If false, the gain will be constant.");
		METASOUND_PARAM(InputMinGainValue, "Min Gain Value", "Minimum gain value when randomizing gain. If randomize gain is false, this value is ignored.");
		METASOUND_PARAM(OutputAudio, "Generated Pulse", "Result.");
	}



	// Operator Class - defines the way your node is described, created and executed
	class CUSTOMMETASOUNDS_API FPulseGenOperator : public TExecutableOperator<FPulseGenOperator>
	{
	private:
	
	public:
		// Constructor
		FPulseGenOperator(
			const FOperatorSettings& InSettings,
			const FFloatReadRef& InPhase,
			const FFloatReadRef& InPeriod,
			const FFloatReadRef& InPulseWidth,
			const FBoolReadRef& InRandomizeGain,
			const FFloatReadRef& InMinGainValue
		):
			  InputPhase(InPhase)
			, InputPeriod(InPeriod)
			, InputPulseWidth(InPulseWidth)
			, InputRandomizeGain(InRandomizeGain)
			, InputMinGainValue(InMinGainValue)
			, OutputAudio(FAudioBufferWriteRef::CreateNew(InSettings))
			, SampleRate(InSettings.GetSampleRate())
			, Time(0.0f)
			, Gain(FMath::FRandRange(*InMinGainValue, 1.0f))
		{
	
		}

		// Helper function for constructing vertex interface
		static const FVertexInterface& DeclareVertexInterface()
		{
			using namespace PulseGenNodeNames;

			static const FVertexInterface Interface(
				FInputVertexInterface(
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputPhase)),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputPeriod)),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputPulseWidth)),
					TInputDataVertex<bool>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputRandomizeGain)),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputMinGainValue))
				),
				FOutputVertexInterface(
					TOutputDataVertex<FAudioBuffer>(METASOUND_GET_PARAM_NAME_AND_METADATA(OutputAudio))
				)
			);

			return Interface;
		}

		// Retrieves necessary metadata about your node
		static const FNodeClassMetadata& GetNodeInfo()
		{
			auto CreateNodeClassMetadata = []() -> FNodeClassMetadata
				{
					FVertexInterface NodeInterface = DeclareVertexInterface();

					FNodeClassMetadata Metadata
					{
						FNodeClassName { StandardNodes::Namespace, "Pulse Generator Node", StandardNodes::AudioVariant },
						1, // Major Version
						0, // Minor Version
						METASOUND_LOCTEXT("PulseGenNodeDisplayName", "Pulse Generator Node"),
						METASOUND_LOCTEXT("PulseGenNodeDesc", "Create a pulse from a waveform described by a curve"),
						PluginAuthor,
						PluginNodeMissingPrompt,
						NodeInterface,
						{  }, // Category Hierarchy 
						{ METASOUND_LOCTEXT("PulseGenNodeKeyword", "Generation")}, // Keywords for searching
						FNodeDisplayStyle{}
					};

					return Metadata;
				};

			static const FNodeClassMetadata Metadata = CreateNodeClassMetadata();
			return Metadata;
		}

		// Allows MetaSound graph to interact with your node's inputs
		virtual FDataReferenceCollection GetInputs() const override
		{
			using namespace PulseGenNodeNames;

			FDataReferenceCollection InputDataReferences;

			InputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(InputPeriod), InputPeriod);
			InputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(InputPhase), InputPhase);
			InputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(InputPulseWidth), InputPulseWidth);
			InputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(InputRandomizeGain), InputRandomizeGain);
			InputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(InputMinGainValue), InputMinGainValue);


			return InputDataReferences;
		}

		//Allows MetaSound graph to interact with your node's outputs
		virtual FDataReferenceCollection GetOutputs() const override
		{
			using namespace PulseGenNodeNames;

			FDataReferenceCollection OutputDataReferences;

			OutputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(OutputAudio), OutputAudio);

			return OutputDataReferences;
		}



		//New Operator API
		static TUniquePtr<IOperator> CreateOperator(const FBuildOperatorParams& InParams, FBuildResults& OutErrors)
		{
			using namespace PulseGenNodeNames;

			const FInputVertexInterfaceData& InputData = InParams.InputData;

			FFloatReadRef Phase= InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputPhase), InParams.OperatorSettings);
			FFloatReadRef Period = InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputPeriod), InParams.OperatorSettings);
			FFloatReadRef PulseWidth = InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputPulseWidth), InParams.OperatorSettings);
			FBoolReadRef RandomizeGain = InputData.GetOrCreateDefaultDataReadReference<bool>(METASOUND_GET_PARAM_NAME(InputRandomizeGain), InParams.OperatorSettings);
			FFloatReadRef MinGainValue = InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputMinGainValue), InParams.OperatorSettings);	
			return MakeUnique<FPulseGenOperator>(InParams.OperatorSettings, Phase,Period,PulseWidth,RandomizeGain,MinGainValue);
		}

		// Primary node functionality
		void Execute()
		{
			float period = *InputPeriod;
			if (period == 0.0f) {
				return;
			}
			float phase = *InputPhase;
			float* out = OutputAudio->GetData();
			int NumFrames = OutputAudio->Num();
			float pw = *InputPulseWidth;
			float t = Time;
			bool rng = *InputRandomizeGain;
			float g = Gain;
			float gmin = *InputMinGainValue;
			if(!rng)
			{
				g = 1.0f;
			}
			float dt = 1.0f / SampleRate / period;
			float t0=(t-dt);
			bool b= (FMath::Fmod(t0 + phase, 1.0f) < pw);
			for (int frame = 0; frame < NumFrames; ++frame)
			{
				bool b0 = b;
				b = (FMath::Fmod(t + phase, 1.0f) < pw);
				if(rng && !b0 && b)
				{
					g = FMath::FRandRange(gmin, 1.0f);
				}
				t += dt;
				out[frame] = b*g;
			}
			Gain = g;
			Time = t;
		}

	private:

		// Inputs
		FFloatReadRef InputPhase;
		FFloatReadRef InputPeriod;
		FFloatReadRef InputPulseWidth;
		FBoolReadRef InputRandomizeGain;
		FFloatReadRef InputMinGainValue;
		// Outputs
		FAudioBufferWriteRef OutputAudio;
		float SampleRate;
		float Time;
		float Gain;
	};

	// Node Class - Inheriting from FNodeFacade is recommended for nodes that have a static FVertexInterface
	class CUSTOMMETASOUNDS_API FPulseGenNode : public FNodeFacade
	{
	public:
		FPulseGenNode(const FNodeInitData& InitData)
			: FNodeFacade(InitData.InstanceName, InitData.InstanceID, TFacadeOperatorClass<FPulseGenOperator>())
		{
		}
	};

	// Register node
	METASOUND_REGISTER_NODE(FPulseGenNode);
}	

#undef LOCTEXT_NAMESPACE
