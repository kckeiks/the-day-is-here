#include "PlaygroundGameMode.h"

bool APlaygroundGameState::ClearPath(const FVector& From, const FVector& To) const
{
    for (const FBox& Box : Obstacles)
        if (FMath::LineBoxIntersection(Box, From, To, To - From)) return false;
    return true;
}

bool APlaygroundGameState::IsOpenGround(const FVector& Point) const
{
    return FMath::Abs(Point.X) < 1550 && FMath::Abs(Point.Y) < 1550 && ClearPath(Point, Point);
}

void APlaygroundGameState::BuildChaseRoutes()
{
    // The arena is static. Solve all corner-to-corner distances once per world.
    for (const FBox& Box : Obstacles)
    {
        for (double X : {Box.Min.X - 2, Box.Max.X + 2})
        for (double Y : {Box.Min.Y - 2, Box.Max.Y + 2})
        {
            const FVector Point(X, Y, 0);
            if (IsOpenGround(Point))
                Corners.Add(Point);
        }
    }
    for (const FVector& A : Corners)
    {
        auto& Row = PathLengths.AddDefaulted_GetRef();
        for (const FVector& B : Corners)
            Row.Add(ClearPath(A, B) ? FVector::Distance(A, B) : UE_BIG_NUMBER);
    }
    for (int32 Via = 0; Via < Corners.Num(); ++Via)
    for (auto& Row : PathLengths)
    for (int32 J = 0; J < Corners.Num(); ++J)
        Row[J] = FMath::Min(Row[J], Row[Via] + PathLengths[Via][J]);
}

bool APlaygroundGameState::FindChaseWaypoint(const FVector& From, const FVector& Player,
    const FVector& Offset, FVector& Next, FVector& StandingSpot) const
{
    // A route to a distant box edge isn't a route to the survivor. Require an
    // open standing spot within contact range, preferring this enemy's slot.
    const FVector Center(Player.X, Player.Y, 0);
    FVector End = Center + Offset;
    if (!IsOpenGround(End))
    {
        bool Found = false;
        for (int32 I = 1; I < 12; ++I)
        {
            const int32 Step = (I % 2) ? (I + 1) / 2 : -I / 2;
            End = Center + Offset.RotateAngleAxis(Step * 30., FVector::UpVector);
            if (IsOpenGround(End))
            {
                Found = true;
                break;
            }
        }
        if (!Found) return false;
    }
    StandingSpot = End;
    return FindGroundWaypoint(From, End, Next);
}

bool APlaygroundGameState::FindGroundWaypoint(const FVector& From, const FVector& End, FVector& Next) const
{
    if (!IsOpenGround(End)) return false;
    if (ClearPath(From, End))
    {
        Next = End;
        return true;
    }

    // Connect the two moving endpoints to the precomputed graph.
    double Best = UE_BIG_NUMBER;
    TArray<int32, TInlineAllocator<48>> Exits;
    for (int32 J = 0; J < Corners.Num(); ++J)
        if (ClearPath(Corners[J], End)) Exits.Add(J);
    for (int32 I = 0; I < Corners.Num(); ++I)
    {
        const double First = FVector::Distance(From, Corners[I]);
        if (First < .01 || !ClearPath(From, Corners[I])) continue;
        for (int32 J : Exits)
        {
            const double Cost = First + PathLengths[I][J] + FVector::Distance(Corners[J], End);
            if (Cost < Best)
            {
                Best = Cost;
                Next = Corners[I];
            }
        }
    }
    return Best < UE_BIG_NUMBER;
}
