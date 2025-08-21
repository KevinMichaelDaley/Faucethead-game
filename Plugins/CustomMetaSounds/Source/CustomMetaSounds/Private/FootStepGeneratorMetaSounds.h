#pragma once
#include "CoreMinimal.h"
#include "MetasoundExecutableOperator.h"         // TExecutableOperator class
#include "MetasoundPrimitives.h"                 // ReadRef and WriteRef descriptions for bool, int32, float, and string
#include "MetasoundNodeRegistrationMacro.h"      // METASOUND_LOCTEXT and METASOUND_REGISTER_NODE macros
#include "MetasoundStandardNodesNames.h"         // StandardNodes namespace
#include "MetasoundFacade.h"				     // FNodeFacade class, eliminates the need for a fair amount of boilerplate code
#include "footsteps.h"                           // Footstep sound data
#include "MetasoundParamHelper.h"                // METASOUND_PARAM and METASOUND_GET_PARAM family of macros
#define LOCTEXT_NAMESPACE "MetasoundStandardNodes_MetaSoundStepGen Node"


namespace Metasound
{
	// Vertex Names - define your node's inputs and outputs here
	namespace StepGenNodeNames
	{
		METASOUND_PARAM(InputPhase, "Phase", "Phase offset");
		METASOUND_PARAM(InputPeriod, "Period", "Pulse period in seconds");
		METASOUND_PARAM(InputPulseWidth, "Pulse Duty Cycle", "Pulse width / pulse period");
		METASOUND_PARAM(InputRandomizeGain, "Randomize Gain", "If true, the gain of the pulse will be randomized each time it is generated. If false, the gain will be constant.");
		METASOUND_PARAM(InputMinGainValue, "Min Gain Value", "Minimum gain value when randomizing gain. If randomize gain is false, this value is ignored.");
        METASOUND_PARAM(InputStepIndex1, "Step Index 1", "Index of the first sound in the wav bank");
        METASOUND_PARAM(InputStepIndex2, "Step Index 2", "Index of the second sound in the wav bank");
        METASOUND_PARAM(InputStepIndex3, "Step Index 3", "Index of the third sound in the wav bank");
        METASOUND_PARAM(InputStepIndex4, "Step Index 4", "Index of the fourth sound in the wav bank");
        METASOUND_PARAM(InputStepIndex5, "Step Index 5", "Index of the fifth sound in the wav bank");
        METASOUND_PARAM(InputStepIndex6, "Step Index 6", "Index of the sixth sound in the wav bank");
		METASOUND_PARAM(OutputAudio, "Generated Step", "Result.");
	}



	// Operator Class - defines the way your node is described, created and executed
	class CUSTOMMETASOUNDS_API FStepGenOperator : public TExecutableOperator<FStepGenOperator>
	{
	private:
	
	public:
		// Constructor
		FStepGenOperator(
			const FOperatorSettings& InSettings,
			const FFloatReadRef& InPhase,
			const FFloatReadRef& InPeriod,
			const FFloatReadRef& InPulseWidth,
			const FBoolReadRef& InRandomizeGain,
			const FFloatReadRef& InMinGainValue,
            const FInt32ReadRef& InStepIndex1,
            const FInt32ReadRef& InStepIndex2,
            const FInt32ReadRef& InStepIndex3,
            const FInt32ReadRef& InStepIndex4,
            const FInt32ReadRef& InStepIndex5,
            const FInt32ReadRef& InStepIndex6
		):
			  InputPhase(InPhase)
			, InputPeriod(InPeriod)
			, InputPulseWidth(InPulseWidth)
			, InputRandomizeGain(InRandomizeGain)
			, InputMinGainValue(InMinGainValue)
            , InputStepIndex1(InStepIndex1)
            , InputStepIndex2(InStepIndex2)
            , InputStepIndex3(InStepIndex3)
            , InputStepIndex4(InStepIndex4)
            , InputStepIndex5(InStepIndex5)
            , InputStepIndex6(InStepIndex6)
			, OutputAudio(FAudioBufferWriteRef::CreateNew(InSettings))
			, SampleRate(InSettings.GetSampleRate())
			, Time(0.0f)
			, Gain(FMath::FRandRange(*InMinGainValue, 1.0f))
            , idx(0)
		{
	
		}

		// Helper function for constructing vertex interface
		static const FVertexInterface& DeclareVertexInterface()
		{
			using namespace StepGenNodeNames;

			static const FVertexInterface Interface(
				FInputVertexInterface(
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputPhase)),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputPeriod)),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputPulseWidth)),
					TInputDataVertex<bool>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputRandomizeGain)),
					TInputDataVertex<float>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputMinGainValue)),
					TInputDataVertex<int32>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputStepIndex1)),
					TInputDataVertex<int32>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputStepIndex2)),
					TInputDataVertex<int32>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputStepIndex3)),
					TInputDataVertex<int32>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputStepIndex4)),
					TInputDataVertex<int32>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputStepIndex5)),
					TInputDataVertex<int32>(METASOUND_GET_PARAM_NAME_AND_METADATA(InputStepIndex6))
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
						FNodeClassName { StandardNodes::Namespace, "Step Generator Node", StandardNodes::AudioVariant },
						1, // Major Version
						0, // Minor Version
						METASOUND_LOCTEXT("StepGen NodeDisplayName", "Step Generator Node"),
						METASOUND_LOCTEXT("StepGen NodeDesc", "Create a step from a waveform described by a curve"),
						PluginAuthor,
						PluginNodeMissingPrompt,
						NodeInterface,
						{  }, // Category Hierarchy 
						{ METASOUND_LOCTEXT("StepGen NodeKeyword", "Generation")}, // Keywords for searching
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
			using namespace StepGenNodeNames;

			FDataReferenceCollection InputDataReferences;

			InputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(InputPeriod), InputPeriod);
			InputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(InputPhase), InputPhase);
			InputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(InputPulseWidth), InputPulseWidth);
			InputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(InputRandomizeGain), InputRandomizeGain);
			InputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(InputMinGainValue), InputMinGainValue);
            InputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(InputStepIndex1), InputStepIndex1);
            InputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(InputStepIndex2), InputStepIndex2);
            InputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(InputStepIndex3), InputStepIndex3);
            InputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(InputStepIndex4), InputStepIndex4);
            InputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(InputStepIndex5), InputStepIndex5);
            InputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(InputStepIndex6), InputStepIndex6);

			return InputDataReferences;
		}

		//Allows MetaSound graph to interact with your node's outputs
		virtual FDataReferenceCollection GetOutputs() const override
		{
			using namespace StepGenNodeNames;

			FDataReferenceCollection OutputDataReferences;

			OutputDataReferences.AddDataReadReference(METASOUND_GET_PARAM_NAME(OutputAudio), OutputAudio);

			return OutputDataReferences;
		}



		//New Operator API
		static TUniquePtr<IOperator> CreateOperator(const FBuildOperatorParams& InParams, FBuildResults& OutErrors)
		{
			using namespace StepGenNodeNames;

			const FInputVertexInterfaceData& InputData = InParams.InputData;

			FFloatReadRef Phase= InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputPhase), InParams.OperatorSettings);
			FFloatReadRef Period = InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputPeriod), InParams.OperatorSettings);
			FFloatReadRef PulseWidth = InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputPulseWidth), InParams.OperatorSettings);
			FBoolReadRef RandomizeGain = InputData.GetOrCreateDefaultDataReadReference<bool>(METASOUND_GET_PARAM_NAME(InputRandomizeGain), InParams.OperatorSettings);
			FFloatReadRef MinGainValue = InputData.GetOrCreateDefaultDataReadReference<float>(METASOUND_GET_PARAM_NAME(InputMinGainValue), InParams.OperatorSettings);	
            FInt32ReadRef StepIndex1 = InputData.GetOrCreateDefaultDataReadReference<int32>(METASOUND_GET_PARAM_NAME(InputStepIndex1), InParams.OperatorSettings);
            FInt32ReadRef StepIndex2 = InputData.GetOrCreateDefaultDataReadReference<int32>(METASOUND_GET_PARAM_NAME(InputStepIndex2), InParams.OperatorSettings);
            FInt32ReadRef StepIndex3 = InputData.GetOrCreateDefaultDataReadReference<int32>(METASOUND_GET_PARAM_NAME(InputStepIndex3), InParams.OperatorSettings);
            FInt32ReadRef StepIndex4 = InputData.GetOrCreateDefaultDataReadReference<int32>(METASOUND_GET_PARAM_NAME(InputStepIndex4), InParams.OperatorSettings);
            FInt32ReadRef StepIndex5 = InputData.GetOrCreateDefaultDataReadReference<int32>(METASOUND_GET_PARAM_NAME(InputStepIndex5), InParams.OperatorSettings);
            FInt32ReadRef StepIndex6 = InputData.GetOrCreateDefaultDataReadReference<int32>(METASOUND_GET_PARAM_NAME(InputStepIndex6), InParams.OperatorSettings);
			return MakeUnique<FStepGenOperator>(InParams.OperatorSettings, Phase,Period,PulseWidth,RandomizeGain,MinGainValue, StepIndex1, StepIndex2, StepIndex3, StepIndex4, StepIndex5, StepIndex6);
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
                if(t<period){
                    t+=dt;
                    continue;
                }
				bool b0 = b;
				b = (FMath::Fmod(t + phase, 1.0f) < pw);
				if(rng && !b0 && b)
				{
					g = FMath::FRandRange(gmin, 1.0f);
                    idx=FMath::RandRange(1,6);
                    if(idx==1){
                        idx=*InputStepIndex1;
                    }else if(idx==2){
                        idx=*InputStepIndex2;
                    }else if(idx==3){
                        idx=*InputStepIndex3;
                    }else if(idx==4){
                        idx=*InputStepIndex4;
                    }else if(idx==5){
                        idx=*InputStepIndex5;
                    }else if(idx==6){
                        idx=*InputStepIndex6;
                    }
				}
                int sampleIndex=idx*44100*2;
                int sampleIndexOffset=FMath::Fmod((t+phase)*44100*2,44100*2);
                if(sampleIndex+sampleIndexOffset>=bank_length){continue;}
                if(idx>filenames_length-1){ continue;}
				t += dt;
				out[frame] = g*b*bank[sampleIndex + sampleIndexOffset];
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
        FInt32ReadRef InputStepIndex1;
        FInt32ReadRef InputStepIndex2;
        FInt32ReadRef InputStepIndex3;
        FInt32ReadRef InputStepIndex4;
        FInt32ReadRef InputStepIndex5;
        FInt32ReadRef InputStepIndex6;
		// Outputs
		FAudioBufferWriteRef OutputAudio;
		float SampleRate;
		float Time;
		float Gain;
        int idx;
	};

	// Node Class - Inheriting from FNodeFacade is recommended for nodes that have a static FVertexInterface
	class CUSTOMMETASOUNDS_API FStepGenNode : public FNodeFacade
	{
	public:
		FStepGenNode(const FNodeInitData& InitData)
			: FNodeFacade(InitData.InstanceName, InitData.InstanceID, TFacadeOperatorClass<FStepGenOperator>())
		{
		}
	};

	// Register node
	METASOUND_REGISTER_NODE(FStepGenNode);
}	

#undef LOCTEXT_NAMESPACE
