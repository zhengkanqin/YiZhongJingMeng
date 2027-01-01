#pragma once
#include "CoreMinimal.h"
#include "DreamExam.h"

// StudyProps.py builds a 42 x 28 cm sheet. Coordinates on it are independent
// of render-target resolution, monitor aspect ratio and desktop DPI.
namespace ExamDesk
{
    constexpr float Width=1126.f,Height=756.f;
    constexpr float SitDuration=.66f,OpenDuration=.72f;
    constexpr float LineY(int Row){return 293.f+71.f*Row;}
    inline FVector OnPage(double U,double V,double Lift=0.)
    {
        return FVector(28.*(.5-V/Height),42.*(U/Width-.5),Lift);
    }
    inline double FocalLength(double W,double H){return FMath::Min(W*.892,H*1.24);}
    inline float LensFov(double W,double H)
    {
        return FMath::RadiansToDegrees(2.*FMath::Atan2(.5*W,FocalLength(W,H)));
    }
    inline double CoverLift(double U,double V,double Open=0.)
    {
        return .135+.39*(1.-Open)*FMath::Pow(FMath::Clamp(U/Width,0.,1.),20.)*FMath::Pow(FMath::Clamp(V/Height,0.,1.),7.);
    }
    inline FVector2D Project(const FTransform& Desk,double W,double H,double U,double V,bool Cover=false)
    {
        const FVector P=Desk.TransformPosition(OnPage(U,V,Cover?CoverLift(U,V):0.));
        return FVector2D(.5*W,.5*H)+FVector2D(P.Y,-P.Z)*(FocalLength(W,H)/P.X);
    }
    inline FVector2D Unproject(const FTransform& Desk,double W,double H,double X,double Y,bool Cover=false)
    {
        if(W<=0||H<=0||X<0||Y<0||X>=W||Y>=H)return FVector2D(-1.,-1.);
        const double F=FocalLength(W,H);
        const FVector Eye=Desk.InverseTransformPosition(FVector::ZeroVector);
        const FVector D=Desk.InverseTransformVector(FVector(F,X-.5*W,.5*H-Y));
        if(FMath::Abs(D.Z)<.00001||Eye.Z*D.Z>=0.)return FVector2D(-1.,-1.);
        auto Intersect=[&](double Z)
        {
            const FVector P=Eye+D*((Z-Eye.Z)/D.Z);
            return FVector2D((.5+P.Y/42.)*Width,(.5-P.X/28.)*Height);
        };
        FVector2D UV=Intersect(Cover?.135:0.);
        if(Cover)for(int I=0;I<3;++I)UV=Intersect(CoverLift(UV.X,UV.Y));
        return UV;
    }
    inline int CoverAction(FVector2D UV)
    {
        if(UV.X<0||UV.X>Width||UV.Y<0||UV.Y>Height)return INDEX_NONE;
        return UV.X<=239&&UV.Y>=621?DreamExam::Close:DreamExam::Open;
    }
    template<class TZones>
    int ActionAt(const TZones& Zones,FVector2D UV)
    {
        for(const auto& Zone:Zones)if(Zone.Bounds.IsInsideOrOn(UV))return Zone.Id;
        return INDEX_NONE;
    }
    // A single path drives both the wet ink on the page and the physical nib.
    inline FVector2D Mark(int Option,double Fraction)
    {
        const FVector2D A(939,LineY(Option)+1),B=A+FVector2D(9,8),C=A+FVector2D(31,-13);
        return Fraction<.31?FMath::Lerp(A,B,Fraction/.31):FMath::Lerp(B,C,(Fraction-.31)/.69);
    }
    constexpr float StrokeTime=.56f,TouchAt=.187f,LiftAt=.367f;
    inline double InkProgress(float Left)
    {
        return FMath::Clamp(double((StrokeTime-Left-TouchAt)/(LiftAt-TouchAt)),0.,1.);
    }
    inline FTransform RestPose()
    {
        // The nib rests on the outer paper margin. The sleeve touches the
        // lower right of the wooden desktop, 0.58 cm below the sheet.
        return FTransform(FRotator(1.7,1.5,1.85),OnPage(1113,462,.06));
    }
    inline FTransform WritePose(const FTransform& Start,int Row,float Left)
    {
        const float T=StrokeTime-Left;
        const FVector2D Ink=Mark(Row,InkProgress(Left));
        const FVector Contact=OnPage(Ink.X,Ink.Y,.018);
        const FQuat Wrist=FRotator(.2,2.8-1.2*Row,.9).Quaternion();
        if(T>=TouchAt&&T<=LiftAt)return FTransform(Wrist,Contact);
        const bool Return=T>LiftAt;
        const double A=Return?1.-FMath::SmoothStep(LiftAt,StrokeTime,T):FMath::SmoothStep(0.f,TouchAt,T);
        const FTransform From=Return?RestPose():Start;
        const FVector Arc(0,0,4.*A*(1.-A)*1.23);
        return FTransform(FQuat::Slerp(From.GetRotation(),Wrist,A),FMath::Lerp(From.GetLocation(),Contact,A)+Arc);
    }
}
