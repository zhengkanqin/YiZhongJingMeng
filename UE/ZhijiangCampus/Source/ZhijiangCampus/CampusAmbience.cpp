#include "CampusGuide.h"
#include "DreamGear.h"
#include "DreamBook.h"
#include "DreamStorm.h"
#include "CampusWalker.h"
#include "CampusPlaces.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

// Original field ambience. No sample files, songs or audio device access outside UE.
// The short PCM queue keeps footsteps synchronous while limiting game thread work.
void ACampusGuide::InitAudio()
{
    if(FParse::Param(FCommandLine::Get(),TEXT("NoSound")))return;
    Ambience=NewObject<USoundWaveProcedural>(this);
    Ambience->SetSampleRate(24000);
    Ambience->NumChannels=1;
    Ambience->Duration=INDEFINITELY_LOOPING_DURATION;
    Ambience->bLooping=false;
    Ambience->bProcedural=true;
    Ambience->bCanProcessAsync=true;
    Ambience->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
    AudioTick(0);
    Voice=UGameplayStatics::SpawnSound2D(this,Ambience,.76f,1.f,0,nullptr,false,false);
}
void ACampusGuide::MenuTone(int Type)
{
    if(!bSound||(!Ambience&&!bIsTest))return;
    TickKind=Type;
    TickAge=0.f;
}
void ACampusGuide::AudioTick(float Dt)
{
    if(!Ambience)return;
    const int Need=FMath::Clamp(2304-Ambience->GetAvailableAudioByteCount()/2,0,2304);
    if(Need<128)return;
    int16 Pcm[2304];
    RenderPcm(Dt,Pcm,Need);
    Ambience->QueueAudio(reinterpret_cast<const uint8*>(Pcm),Need*sizeof(int16));
}
void ACampusGuide::RenderPcm(float Dt,int16* Pcm,int Need)
{
    check(Need>0&&Need<=2304);
    const FVector P=Walker->GetActorLocation();
    const float Speed=Walker->GetVelocity().Size2D();
    const bool Silent=Walker->Gear&&Walker->Gear->IsInvisible();
    const bool Walk=Page==ECampusPage::Walk && !bFree && !Silent && Walker->GetCharacterMovement()->IsMovingOnGround();
    if(Silent)FootAge=.23f;
    if(Walk && Speed>30.f)
    {
        AudioDistance+=Speed*Dt;
        if(AudioDistance>FMath::Clamp(76.f+Speed*.118f,80.f,150.f))
        {
            AudioDistance=0; FootAge=0; bLeftFoot=!bLeftFoot;
            StepLevel=FMath::Clamp(Speed/490.f,.5f,1.15f);
        }
    }
    else AudioDistance=57.f;
    constexpr int Rate=24000;
    constexpr float DtSample=1.f/Rate;
    float Effects[2304]={};
    if(Walker->Gear)Walker->Gear->MixAudio(Effects,Need,DtSample);
    if(Storm)Storm->Sound(Effects,Need,DtSample);
    if(!bSound && AudioLevel<.0001f)
    {
        FMemory::Memzero(Pcm,Need*sizeof(int16));
        TickAge=2.f;FootAge=2.f;
        return;
    }
    const bool InMenu=Page!=ECampusPage::Walk&&Page!=ECampusPage::Film;
    const FString Region=InMenu?FString():CampusPlaces::Label(P);
    const bool InHall=Books||Region==TEXT("综合楼门厅") || Region==TEXT("报告厅") || Region==TEXT("室内综合馆");
    const bool Tower=FMath::Abs(P.Y)<1998. && P.X>17850. && P.X<20350. && P.Z>144.;
    const bool Inside=InMenu || bInLakeStudy || Tower || CampusRooms::Find(P)!=INDEX_NONE || Region.Contains(TEXT("阅览")) || InHall ||
        Region.Contains(TEXT("寝室")) || Region==TEXT("公寓走廊") || Region==TEXT("公寓楼梯") ||
        Region==TEXT("食堂") || Region==TEXT("二楼餐厅");
    const float Interior=Inside?.34f:1.f;
    const float Water=bInLakeStudy?.78f:Region==TEXT("湖畔")?FMath::Clamp(float(1.-FMath::Abs(FVector::Dist2D(P,FVector(24870,8140,0))-3700.)/2120.),0.f,1.f):0.f;
    const float WindAmount=Interior*(.84f+.24f*FMath::Sin(GetWorld()->GetTimeSeconds()*.47f));
    for(int I=0;I<Need;I++)
    {
        AudioLevel+=((bSound?1.f:0.f)-AudioLevel)*.0017f;
        const float Noise=AudioRandom.FRand()*2.f-1.f;
        WindSlow+=(Noise-WindSlow)*.026f;
        WindFine+=(Noise-WindFine)*.002f;
        WaterLow+=(Noise-WaterLow)*.164f;
        float Sample=(WindSlow-WindFine)*(.065f*WindAmount+Airflow*.112f) + (WaterLow-WindSlow)*Water*.047f;
        float Step=0;
        if(FootAge<.23f)
        {
            FootNoise+=(Noise-FootNoise)*(Inside?.091f:.148f);
            const float Heel=FMath::Exp(-FootAge*38.f)*(1.f-FMath::Exp(-FootAge*700.f));
            const float Toe=FMath::Exp(-FMath::Abs(FootAge-.053f)*47.f);
            const float Bass=FMath::Sin(FootAge*(bLeftFoot?670.f:711.f))*.057f;
            Step=((FootNoise*.57f+Bass)*Heel+Toe*(.23f*FootNoise+.037f*Noise))*StepLevel;
            FootAge+=DtSample;
        }
        // Two short reflections and a soft decay for the open hall volumes.
        constexpr int EchoSamples=UE_ARRAY_COUNT(FootEcho);
        const float Early=FootEcho[(FootEchoIndex+EchoSamples-1481)%EchoSamples];
        const float Late=FootEcho[FootEchoIndex];
        Sample+=Step+(InHall?.27f*Early+.13f*Late:0.f);
        FootEcho[FootEchoIndex]=InHall?Step+.23f*Late+.11f*Early:0.f;
        FootEchoIndex=(FootEchoIndex+1)%EchoSamples;
        BirdWait-=DtSample;
        if(BirdWait<0)
        {
            BirdWait=AudioRandom.FRandRange(5.6f,14.2f);
            BirdAge=0; BirdPitch=AudioRandom.FRandRange(2240.f,3380.f);
            BirdPhase=0;
        }
        if(!InMenu&&!Books&&BirdAge<.49f)
        {
            const float A=BirdAge<.21f?BirdAge:BirdAge-.27f;
            if(A>0 && A<.163f)
            {
                const float W=FMath::Sin(A*19.27f);
                const float Freq=BirdPitch*(1.f+.17f*W-.74f*A+.024f*FMath::Sin(A*132.f));
                BirdPhase+=2.f*PI*DtSample*Freq;
                Sample+=.009f*Interior*W*W*FMath::Sin(BirdPhase);
            }
            BirdAge+=DtSample;
        }
        if(TickAge<.59f&&TickKind>=5)
        {
            const float T=TickAge;
            if(TickKind>=8&&TickKind<=11)
            {
                // Fluttering leaves, a short rush of air and a damp low thud.
                const float Grain=WaterLow-WindSlow;
                if(TickKind==8||TickKind==11)
                {
                    const float Pulse=FMath::Sin(T*(TickKind==8?43.f:82.f)+T*T*65);
                    const float Envelope=FMath::Exp(-T*6.f)*(1-FMath::Exp(-T*120.f));
                    Sample+=(Grain*.24f+Noise*.069f)*Envelope*Pulse*Pulse;
                }
                if(TickKind==9)
                {
                    const float Gust=FMath::Exp(-FMath::Square((T-.068f)*18));
                    Sample+=Gust*(.32f*WindSlow+.12f*Grain+.039f*FMath::Sin(T*(2600-1943*T)));
                }
                if(TickKind>=10)
                    Sample+=(WindSlow*.33f+Grain*.13f+.085f*FMath::Sin(T*(511-418*T)))*FMath::Exp(-T*12.f);
            }
            else if(TickKind==5)
                Sample+=(Noise*.12f+FMath::Sin(T*8036)*.126f)*FMath::Exp(-133.f*T)
                    +WindSlow*.25f*FMath::Exp(-FMath::Abs(T-.038f)*103.f);
            else if(TickKind==6)
                Sample+=(Noise*.097f+FMath::Sin(T*2740.f)*.12f)*FMath::Exp(-68*T)
                    +(.125f*FMath::Sin(T*397.f)+WaterLow*.39f)*FMath::Exp(-FMath::Abs(T-.432f)*45);
            else
                Sample+=(WindSlow*.44f+Noise*.022f)*FMath::Exp(-FMath::Square((T-.174f)*7.f))
                    +FMath::Sin(T*418.f)*.074f*FMath::Exp(-FMath::Abs(T-.395f)*30);
            TickAge+=DtSample;
        }
        else if(TickAge<.47f&&(TickKind==3||TickKind==4))
        {
            const float T=TickAge;
            const float First=FMath::Exp(-FMath::Square((T-.098f)*54.f));
            const float Second=FMath::Exp(-FMath::Square((T-.179f)*27.f));
            const float Scratch=(Noise-WaterLow)*(.078f+.021f*FMath::Sin(T*487.f));
            Sample+=TickKind==3?Scratch*(First*.75f+Second):
                (.082f*Noise+.161f*WaterLow)*FMath::Exp(-FMath::Square((T-.096f)*17.f));
            TickAge+=DtSample;
        }
        else if(TickAge<.47f)
        {
            // Soft dry wood on focus. A resonant lower strike on acceptance.
            const float T=TickAge, Pitch=TickKind==0?920.f:TickKind==1?428.f:320.f;
            const float Phase=2.f*PI*T*Pitch;
            const float Amp=TickKind==0?.056f:.097f;
            const float Tail=FMath::Exp(-T*(TickKind==0?41.f:11.7f));
            Sample+=Amp*FMath::Min(T*1250.f,1.f)*(Tail*(FMath::Sin(Phase)+.21f*FMath::Sin(Phase*2.74f))+
                        FMath::Exp(-T*140.f)*(.46f*Noise+.35f*FMath::Sin(Phase*1.45f)));
            TickAge+=DtSample;
        }
        Pcm[I]=int16(FMath::Clamp((Sample+Effects[I])*AudioLevel,-.99f,.99f)*32767.f);
    }
}
