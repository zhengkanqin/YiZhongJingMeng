#pragma once
#include "CoreMinimal.h"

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
    inline FVector2D Project(const FTransform& Desk,double W,double H,double U,double V)
    {
        const FVector P=Desk.TransformPosition(OnPage(U,V));
        return FVector2D(.5*W,.5*H)+FVector2D(P.Y,-P.Z)*(FocalLength(W,H)/P.X);
    }
    inline FVector2D Unproject(const FTransform& Desk,double W,double H,double X,double Y)
    {
        const double F=FocalLength(W,H);
        const FVector Eye=Desk.InverseTransformPosition(FVector::ZeroVector);
        const FVector D=Desk.InverseTransformVector(FVector(F,X-.5*W,.5*H-Y));
        if(FMath::Abs(D.Z)<.00001||Eye.Z*D.Z>=0.)return FVector2D(-1.,-1.);
        const FVector P=Eye-D*(Eye.Z/D.Z);
        return FVector2D((.5+P.Y/42.)*Width,(.5-P.X/28.)*Height);
    }
    // A single path drives both the wet ink on the page and the physical nib.
    inline FVector2D Mark(int Option,double Fraction)
    {
        const FVector2D A(939,LineY(Option)+1),B=A+FVector2D(9,8),C=A+FVector2D(31,-13);
        return Fraction<.31?FMath::Lerp(A,B,Fraction/.31):FMath::Lerp(B,C,(Fraction-.31)/.69);
    }
    inline double InkProgress(float Left)
    {
        return FMath::Clamp(1.-(Left-.107)/.171,0.,1.);
    }
}
