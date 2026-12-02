// Asset Graph Exporter

#include "AGEMcpAnim.h"
#include "AnimPose.h"
#include "Animation/AnimCompositeBase.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/BlendSpace.h"
#include "Animation/BlendSpace1D.h"
#include "Animation/Skeleton.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/PackageName.h"

namespace AGE::McpAnimDetail
{
	constexpr int32 DefaultRows = 10;
	constexpr int32 MaxRows = 500;
	constexpr int32 MaxFolderAnimations = 500;

	double Clean(double Value)
	{
		return FMath::Abs(Value) < 0.05 ? 0.0 : Value;
	}

	FString VectorText(const FVector& Vector)
	{
		return FString::Printf(TEXT("(%.1f, %.1f, %.1f)"), Clean(Vector.X), Clean(Vector.Y), Clean(Vector.Z));
	}

	/** Up to three decimals, without trailing zeros. */
	FString Seconds(double Value)
	{
		FString Text = FString::Printf(TEXT("%.3f"), Value);
		while (Text.EndsWith(TEXT("0")))
		{
			Text.LeftChopInline(1);
		}
		Text.RemoveFromEnd(TEXT("."));
		return Text;
	}

	UObject* LoadAsset(const FString& Path)
	{
		const FString ObjectPath = Path.Contains(TEXT(".")) ? Path : FString::Printf(TEXT("%s.%s"), *Path, *FPackageName::GetShortName(Path));
		return LoadObject<UObject>(nullptr, *ObjectPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}

	UAnimSequenceBase* LoadAnimation(const FString& Path, FString& OutError)
	{
		UObject* Object = LoadAsset(Path);
		UAnimSequenceBase* Animation = Cast<UAnimSequenceBase>(Object);
		if (!Animation)
		{
			OutError = Object ? FString::Printf(TEXT("%s is a %s, not an animation sequence, montage or composite."), *Path, *Object->GetClass()->GetName())
				: FString::Printf(TEXT("Asset not found: %s. Use age_find_assets with class AnimSequence to look up paths."), *Path);
		}
		return Animation;
	}

	struct FInfo
	{
		const UAnimSequenceBase* Animation = nullptr;
		double Length = 0.0;
		int32 Frames = 0;
		FFrameRate Rate;
		TArray<FName> Tracks;
	};

	FInfo InfoOf(const UAnimSequenceBase& Animation)
	{
		FInfo Info;
		Info.Animation = &Animation;
		Info.Length = Animation.GetPlayLength();
		const IAnimationDataModel* Model = Animation.GetDataModel();
		Info.Rate = Model ? Model->GetFrameRate() : Animation.GetSamplingFrameRate();
		Info.Frames = Model ? Model->GetNumberOfFrames() : FMath::RoundToInt32(Info.Rate.AsDecimal() * Info.Length);
		if (Model)
		{
			Model->GetBoneTrackNames(Info.Tracks);
		}
		return Info;
	}

	FString SummaryLine(const FInfo& Info)
	{
		const UAnimSequenceBase& Animation = *Info.Animation;
		const USkeleton* Skeleton = Animation.GetSkeleton();
		const UAnimSequence* Sequence = Cast<UAnimSequence>(&Animation);
		TArray<FString> Flags;
		if (Animation.HasRootMotion())
		{
			Flags.Add(TEXT("root motion on"));
		}
		if (Animation.IsValidAdditive())
		{
			Flags.Add(TEXT("additive"));
		}
		return FString::Printf(TEXT("%s (%s): %s s, %d frames at %s fps, skeleton %s, tracks for %d of %d bones%s"), *Animation.GetPackage()->GetName(), *Animation.GetClass()->GetName(),
			*Seconds(Info.Length), Info.Frames, *Seconds(Info.Rate.AsDecimal()), Skeleton ? *Skeleton->GetPackage()->GetName() : TEXT("(none)"),
			Info.Tracks.Num(), Skeleton ? Skeleton->GetReferenceSkeleton().GetRawBoneNum() : 0,
			Flags.IsEmpty() ? TEXT("") : *(TEXT(", ") + FString::Join(Flags, TEXT(", "))));
	}

	/** A montage has no frames or pose of its own: its length, sections and the animations its slots play, and those animations' paths. */
	TArray<FString> MontageLines(const UAnimMontage& Montage, TArray<FString>& OutAnimations)
	{
		const USkeleton* Skeleton = Montage.GetSkeleton();
		TArray<FString> Lines;
		Lines.Add(FString::Printf(TEXT("%s (AnimMontage): %s s, slot group %s, skeleton %s%s"), *Montage.GetPackage()->GetName(), *Seconds(Montage.GetPlayLength()),
			*Montage.GetGroupName().ToString(), Skeleton ? *Skeleton->GetPackage()->GetName() : TEXT("(none)"), Montage.HasRootMotion() ? TEXT(", root motion on") : TEXT("")));
		TArray<FString> Sections;
		for (const FCompositeSection& Section : Montage.CompositeSections)
		{
			Sections.Add(FString::Printf(TEXT("%s at %s s%s"), *Section.SectionName.ToString(), *Seconds(Section.GetTime()),
				Section.NextSectionName.IsNone() ? TEXT("") : *FString::Printf(TEXT(" -> %s"), *Section.NextSectionName.ToString())));
		}
		Lines.Add(TEXT("sections: ") + (Sections.IsEmpty() ? FString(TEXT("(none)")) : FString::Join(Sections, TEXT(", "))));
		for (const FSlotAnimationTrack& Slot : Montage.SlotAnimTracks)
		{
			TArray<FString> Segments;
			for (const FAnimSegment& Segment : Slot.AnimTrack.AnimSegments)
			{
				const UAnimSequenceBase* Reference = Segment.GetAnimReference();
				const FString Path = Reference ? Reference->GetPackage()->GetName() : FString(TEXT("(none)"));
				if (Reference)
				{
					OutAnimations.AddUnique(Path);
				}
				Segments.Add(FString::Printf(TEXT("%s to %s s: %s (%s to %s s of it%s%s)"), *Seconds(Segment.StartPos), *Seconds(Segment.GetEndPos()), *Path,
					*Seconds(Segment.AnimStartTime), *Seconds(Segment.AnimEndTime),
					Segment.AnimPlayRate != 1.f ? *FString::Printf(TEXT(", rate %g"), Segment.AnimPlayRate) : TEXT(""),
					Segment.LoopingCount != 1 ? *FString::Printf(TEXT(", %d loops"), Segment.LoopingCount) : TEXT("")));
			}
			Lines.Add(FString::Printf(TEXT("slot %s: %s"), *Slot.SlotName.ToString(), Segments.IsEmpty() ? TEXT("(empty)") : *FString::Join(Segments, TEXT("; "))));
		}
		return Lines;
	}

	/** A blend space has no pose of its own: its axes, and the animations it blends with where each sits on them. */
	TArray<FString> BlendSpaceLines(const UBlendSpace& BlendSpace)
	{
		const USkeleton* Skeleton = BlendSpace.GetSkeleton();
		const int32 Axes = BlendSpace.IsA<UBlendSpace1D>() ? 1 : 2;
		TArray<FString> Lines;
		Lines.Add(FString::Printf(TEXT("%s (%s): %d axes, %d samples, skeleton %s"), *BlendSpace.GetPackage()->GetName(), *BlendSpace.GetClass()->GetName(), Axes,
			BlendSpace.GetNumberOfBlendSamples(), Skeleton ? *Skeleton->GetPackage()->GetName() : TEXT("(none)")));
		TArray<FString> AxisNames;
		for (int32 Axis = 0; Axis < Axes; ++Axis)
		{
			const FBlendParameter& Parameter = BlendSpace.GetBlendParameter(Axis);
			AxisNames.Add(Parameter.DisplayName);
			Lines.Add(FString::Printf(TEXT("axis %s: %s from %g to %g, %d grid divisions%s%s"), Axis == 0 ? TEXT("X") : TEXT("Y"), *Parameter.DisplayName, Parameter.Min, Parameter.Max,
				Parameter.GridNum, Parameter.bSnapToGrid ? TEXT(", snap to grid") : TEXT(""), Parameter.bWrapInput ? TEXT(", wraps around") : TEXT("")));
		}
		Lines.Add(FString::Printf(TEXT("samples at (%s):"), *FString::Join(AxisNames, TEXT(", "))));
		for (const FBlendSample& Sample : BlendSpace.GetBlendSamples())
		{
			const FString Where = Axes == 1 ? FString::Printf(TEXT("%g"), Sample.SampleValue.X) : FString::Printf(TEXT("(%g, %g)"), Sample.SampleValue.X, Sample.SampleValue.Y);
			Lines.Add(FString::Printf(TEXT("%s: %s%s%s%s"), *Where, Sample.Animation ? *Sample.Animation->GetPackage()->GetName() : TEXT("(none)"),
				Sample.RateScale != 1.f ? *FString::Printf(TEXT(", rate %g"), Sample.RateScale) : TEXT(""), Sample.bMirror ? TEXT(", mirrored") : TEXT(""),
				Sample.bUseSingleFrameForBlending ? *FString::Printf(TEXT(", frame %u only"), Sample.FrameIndexToSample) : TEXT("")));
		}
		return Lines;
	}

	/** Each bone must be in the animation's skeleton; an unknown one is reported with the names that contain it. */
	bool CheckBones(const UAnimSequenceBase& Animation, const TArray<FName>& Bones, FString& OutError)
	{
		const USkeleton* Skeleton = Animation.GetSkeleton();
		if (!Skeleton)
		{
			OutError = FString::Printf(TEXT("%s has no skeleton."), *Animation.GetPackage()->GetName());
			return false;
		}
		const FReferenceSkeleton& Reference = Skeleton->GetReferenceSkeleton();
		for (const FName& Bone : Bones)
		{
			if (Reference.FindRawBoneIndex(Bone) != INDEX_NONE)
			{
				continue;
			}
			TArray<FString> Similar;
			for (int32 Index = 0; Index < Reference.GetRawBoneNum() && Similar.Num() < 10; ++Index)
			{
				const FString Name = Reference.GetBoneName(Index).ToString();
				if (Name.Contains(Bone.ToString()) || Bone.ToString().Contains(Name))
				{
					Similar.Add(Name);
				}
			}
			OutError = FString::Printf(TEXT("%s's skeleton has no bone '%s'%s. age_get_asset on the skeleton lists its bones."), *Animation.GetPackage()->GetName(), *Bone.ToString(),
				Similar.IsEmpty() ? TEXT("") : *FString::Printf(TEXT(" (similar: %s)"), *FString::Join(Similar, TEXT(", "))));
			return false;
		}
		return true;
	}

	/** Component-space positions of the bones, as the engine evaluates the pose (raw data, root motion kept in the pose, additive as a full pose). */
	TArray<FVector> Positions(const UAnimSequenceBase& Animation, const TArray<FName>& Bones, double Time)
	{
		FAnimPose Pose;
		UAnimPoseExtensions::GetAnimPoseAtTime(&Animation, Time, FAnimPoseEvaluationOptions(), Pose);
		TArray<FVector> Out;
		for (const FName& Bone : Bones)
		{
			Out.Add(UAnimPoseExtensions::GetBonePose(Pose, Bone, EAnimPoseSpaces::World).GetLocation());
		}
		return Out;
	}

	/** Fastest movement of each bone between two consecutive frames: speed in cm/s and the time it starts at. */
	TArray<FString> PeakSpeeds(const FInfo& Info, const TArray<FName>& Bones)
	{
		TArray<double> Peak;
		TArray<int32> PeakFrame;
		Peak.Init(0.0, Bones.Num());
		PeakFrame.Init(0, Bones.Num());
		TArray<FVector> Previous;
		for (int32 Frame = 0; Frame <= Info.Frames; ++Frame)
		{
			const double Time = FMath::Min(Info.Rate.AsSeconds(Frame), Info.Length);
			const TArray<FVector> Now = Positions(*Info.Animation, Bones, Time);
			for (int32 Index = 0; Frame > 0 && Index < Bones.Num(); ++Index)
			{
				const double Speed = FVector::Dist(Previous[Index], Now[Index]) * Info.Rate.AsDecimal();
				if (Speed > Peak[Index])
				{
					Peak[Index] = Speed;
					PeakFrame[Index] = Frame - 1;
				}
			}
			Previous = Now;
		}
		TArray<FString> Items;
		for (int32 Index = 0; Index < Bones.Num(); ++Index)
		{
			Items.Add(FString::Printf(TEXT("%s %.1f cm/s at %s s (frame %d to %d)"), *Bones[Index].ToString(), Peak[Index],
				*Seconds(Info.Rate.AsSeconds(PeakFrame[Index])), PeakFrame[Index], PeakFrame[Index] + 1));
		}
		return Items;
	}

	TArray<double> RowTimes(double Length, double Step)
	{
		TArray<double> Times;
		for (int32 Row = 0; Row < MaxRows; ++Row)
		{
			const double Time = Row * Step;
			if (Time > Length - 1e-4)
			{
				break;
			}
			Times.Add(Time);
		}
		Times.Add(Length);
		return Times;
	}

	bool ReadBones(const FJsonObject& Arguments, TArray<FName>& OutBones, FString& OutError)
	{
		const TSharedPtr<FJsonValue> Value = Arguments.TryGetField(TEXT("bones"));
		if (!Value.IsValid() || Value->Type == EJson::Null)
		{
			return true;
		}
		TArray<FString> Names;
		if (Value->Type == EJson::String)
		{
			Value->AsString().ParseIntoArray(Names, TEXT(","));
		}
		else if (Value->Type == EJson::Array)
		{
			for (const TSharedPtr<FJsonValue>& Item : Value->AsArray())
			{
				Names.Add(Item->Type == EJson::String ? Item->AsString() : FString());
			}
		}
		for (FString& Name : Names)
		{
			Name.TrimStartAndEndInline();
			if (Name.IsEmpty())
			{
				OutError = TEXT("'bones' must be bone names, e.g. [\"hand_l\", \"foot_r\"].");
				return false;
			}
			OutBones.Add(*Name);
		}
		return true;
	}

	/** One line per animation under a folder, with the bones' peak speeds when asked. */
	AGE::Mcp::FAnimOverviewAnswer FolderOverview(const FString& Folder, const TArray<FName>& Bones)
	{
		FARFilter Filter;
		Filter.PackagePaths.Add(*Folder);
		Filter.bRecursivePaths = true;
		Filter.ClassPaths.Add(UAnimSequence::StaticClass()->GetClassPathName());
		TArray<FAssetData> Assets;
		IAssetRegistry::GetChecked().GetAssets(Filter, Assets);
		if (Assets.IsEmpty())
		{
			return { FString::Printf(TEXT("No AnimSequence asset or folder at %s. Use age_find_assets with class AnimSequence to look up paths."), *Folder), true };
		}
		Assets.Sort([](const FAssetData& A, const FAssetData& B) { return A.PackageName.LexicalLess(B.PackageName); });
		TArray<FString> Lines;
		Lines.Add(FString::Printf(TEXT("%s: %d AnimSequence(s)%s"), *Folder, Assets.Num(),
			Assets.Num() > MaxFolderAnimations ? *FString::Printf(TEXT(", first %d shown"), MaxFolderAnimations) : TEXT("")));
		for (int32 Index = 0; Index < Assets.Num() && Index < MaxFolderAnimations; ++Index)
		{
			const UAnimSequenceBase* Animation = Cast<UAnimSequenceBase>(Assets[Index].GetAsset());
			if (!Animation)
			{
				Lines.Add(FString::Printf(TEXT("%s: could not be loaded"), *Assets[Index].PackageName.ToString()));
				continue;
			}
			const FInfo Info = InfoOf(*Animation);
			FString Line = SummaryLine(Info);
			FString Error;
			if (!Bones.IsEmpty())
			{
				Line += CheckBones(*Animation, Bones, Error) ? TEXT("; peak speed: ") + FString::Join(PeakSpeeds(Info, Bones), TEXT("; ")) : TEXT("; ") + Error;
			}
			Lines.Add(Line);
		}
		return { FString::Join(Lines, TEXT("\n")), false };
	}
}

AGE::Mcp::FAnimOverviewAnswer AGE::Mcp::AnimOverview(const FJsonObject& Arguments)
{
	using namespace AGE::McpAnimDetail;
	FString Path;
	FString ComparePath;
	Arguments.TryGetStringField(TEXT("asset"), Path);
	Arguments.TryGetStringField(TEXT("compare"), ComparePath);
	Path.TrimStartAndEndInline();
	Path.RemoveFromEnd(TEXT("/"));
	ComparePath.TrimStartAndEndInline();
	TArray<FName> Bones;
	FString Error;
	if (!ReadBones(Arguments, Bones, Error))
	{
		return { Error, true };
	}
	double Step = 0.0;
	if (Arguments.TryGetNumberField(TEXT("step"), Step) && Step <= 0.0)
	{
		return { TEXT("'step' is in seconds and must be above 0."), true };
	}

	// A new asset not saved yet has no file but is in memory: it is an asset, not a folder.
	// One deleted in this editor session stays in memory too, no longer an asset.
	const UObject* Unsaved = Path.Contains(TEXT(".")) ? nullptr : FindObject<UObject>(nullptr, *FString::Printf(TEXT("%s.%s"), *Path, *FPackageName::GetShortName(Path)));
	if (!Path.Contains(TEXT(".")) && !FPackageName::DoesPackageExist(Path) && !(Unsaved && Unsaved->IsAsset()))
	{
		if (!ComparePath.IsEmpty())
		{
			return { TEXT("'compare' works with one animation in 'asset', not a folder."), true };
		}
		return FolderOverview(Path, Bones);
	}
	if (const UBlendSpace* BlendSpace = Cast<UBlendSpace>(LoadAsset(Path)))
	{
		TArray<FString> Lines = BlendSpaceLines(*BlendSpace);
		if (!Bones.IsEmpty() || !ComparePath.IsEmpty())
		{
			Lines.Add(TEXT("A blend space has no pose of its own, so 'bones' and 'compare' take one of its sample animations as 'asset'."));
			return { FString::Join(Lines, TEXT("\n")), true };
		}
		return { FString::Join(Lines, TEXT("\n")), false };
	}
	const UAnimSequenceBase* Animation = LoadAnimation(Path, Error);
	const UAnimSequenceBase* Other = Animation && !ComparePath.IsEmpty() ? LoadAnimation(ComparePath, Error) : nullptr;
	if (!Animation || (!ComparePath.IsEmpty() && !Other))
	{
		return { Error, true };
	}
	// The engine evaluates no pose for a montage (UAnimMontage::GetAnimationPose is check(false)), so positions come from its animations.
	for (const UAnimSequenceBase* Asset : { Animation, Other })
	{
		const UAnimMontage* Montage = Cast<UAnimMontage>(Asset);
		if (!Montage || (Asset == Animation && Bones.IsEmpty() && !Other))
		{
			continue;
		}
		TArray<FString> Animations;
		TArray<FString> Lines = MontageLines(*Montage, Animations);
		Lines.Add(FString::Printf(TEXT("A montage has no pose of its own, so 'bones' and 'compare' take one of the animations it plays: %s."),
			Animations.IsEmpty() ? TEXT("(none)") : *FString::Join(Animations, TEXT(", "))));
		return { FString::Join(Lines, TEXT("\n")), true };
	}
	if (const UAnimMontage* Montage = Cast<UAnimMontage>(Animation))
	{
		TArray<FString> Animations;
		TArray<FString> Lines = MontageLines(*Montage, Animations);
		Lines.Add(TEXT("Give one of its animations as 'asset' with 'bones' for bone positions over time."));
		return { FString::Join(Lines, TEXT("\n")), false };
	}
	if (!CheckBones(*Animation, Bones, Error) || (Other && !CheckBones(*Other, Bones, Error)))
	{
		return { Error, true };
	}

	const FInfo Info = InfoOf(*Animation);
	TArray<FString> Lines;
	Lines.Add(SummaryLine(Info));
	TArray<FString> TrackNames;
	for (const FName& Track : Info.Tracks)
	{
		TrackNames.Add(Track.ToString());
	}
	Lines.Add(TEXT("tracks: ") + (TrackNames.IsEmpty() ? FString(TEXT("(none)")) : FString::Join(TrackNames, TEXT(", "))));
	TOptional<FInfo> OtherInfo;
	if (Other)
	{
		OtherInfo = InfoOf(*Other);
		Lines.Add(TEXT("compare: ") + SummaryLine(*OtherInfo));
		TArray<FString> OnlyA;
		TArray<FString> OnlyB;
		for (const FName& Track : Info.Tracks)
		{
			if (!OtherInfo->Tracks.Contains(Track))
			{
				OnlyA.Add(Track.ToString());
			}
		}
		for (const FName& Track : OtherInfo->Tracks)
		{
			if (!Info.Tracks.Contains(Track))
			{
				OnlyB.Add(Track.ToString());
			}
		}
		Lines.Add(FString::Printf(TEXT("tracks only in the first: %s; only in the second: %s"), OnlyA.IsEmpty() ? TEXT("none") : *FString::Join(OnlyA, TEXT(", ")),
			OnlyB.IsEmpty() ? TEXT("none") : *FString::Join(OnlyB, TEXT(", "))));
	}
	if (Bones.IsEmpty())
	{
		Lines.Add(TEXT("Give 'bones' for their component-space positions over time and their peak speed."));
		return { FString::Join(Lines, TEXT("\n")), false };
	}

	if (Step <= 0.0)
	{
		Step = Info.Length > 0.0 ? Info.Length / DefaultRows : 1.0;
	}
	const TArray<double> Times = RowTimes(Info.Length, Step);
	const bool bSameLength = !OtherInfo.IsSet() || FMath::IsNearlyEqual(Info.Length, OtherInfo->Length, 1e-3);
	Lines.Add(FString::Printf(TEXT("component-space positions in cm (raw data, root motion kept in the pose), every %s s%s:"), *Seconds(Step),
		bSameLength ? TEXT("") : TEXT("; the lengths differ, so the second is read at the same fraction of its length")));
	for (const double Time : Times)
	{
		const TArray<FVector> Here = Positions(*Animation, Bones, Time);
		TArray<FString> Items;
		if (!OtherInfo.IsSet())
		{
			for (int32 Index = 0; Index < Bones.Num(); ++Index)
			{
				Items.Add(FString::Printf(TEXT("%s %s"), *Bones[Index].ToString(), *VectorText(Here[Index])));
			}
		}
		else
		{
			const double OtherTime = Info.Length > 0.0 ? Time / Info.Length * OtherInfo->Length : 0.0;
			const TArray<FVector> There = Positions(*Other, Bones, OtherTime);
			for (int32 Index = 0; Index < Bones.Num(); ++Index)
			{
				Items.Add(FString::Printf(TEXT("%s %s vs %s, %.1f apart"), *Bones[Index].ToString(), *VectorText(Here[Index]), *VectorText(There[Index]), FVector::Dist(Here[Index], There[Index])));
			}
		}
		Lines.Add(FString::Printf(TEXT("%s s: %s"), *Seconds(Time), *FString::Join(Items, TEXT("; "))));
	}
	Lines.Add(TEXT("peak speed: ") + FString::Join(PeakSpeeds(Info, Bones), TEXT("; ")));
	if (OtherInfo.IsSet())
	{
		Lines.Add(TEXT("peak speed of the second: ") + FString::Join(PeakSpeeds(*OtherInfo, Bones), TEXT("; ")));
	}
	return { FString::Join(Lines, TEXT("\n")), false };
}
