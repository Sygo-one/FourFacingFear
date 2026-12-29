// Four Facing Fear

#include "MazeGrid.h"
#include "Math/RandomStream.h"

const FIntPoint FMazeGrid::Steps[4] = { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) };

FMazeGrid::FMazeGrid(int32 SizeX, int32 SizeY)
	: Size(SizeX, SizeY)
{
	Passages.Init(false, GetNumGates());
}

bool FMazeGrid::IsInside(const FIntPoint& Cell) const
{
	return Cell.X >= 0 && Cell.X < Size.X && Cell.Y >= 0 && Cell.Y < Size.Y;
}

int32 FMazeGrid::GetGate(const FIntPoint& Cell, const FIntPoint& Step) const
{
	// Belongs to the first of the two cells
	const FIntPoint First(FMath::Min(Cell.X, Cell.X + Step.X), FMath::Min(Cell.Y, Cell.Y + Step.Y));
	return GetIndex(First) * 2 + (Step.X != 0 ? 0 : 1);
}

void FMazeGrid::GetGateSides(int32 Gate, FIntPoint& OutCell, FIntPoint& OutStep) const
{
	OutCell = GetCell(Gate / 2);
	OutStep = Gate % 2 == 0 ? FIntPoint(1, 0) : FIntPoint(0, 1);
}

bool FMazeGrid::IsPassage(const FIntPoint& Cell, const FIntPoint& Step) const
{
	return IsInside(Cell) && IsInside(Cell + Step) && Passages[GetGate(Cell, Step)];
}

void FMazeGrid::AddPassage(const FIntPoint& Cell, const FIntPoint& Step)
{
	if (IsInside(Cell) && IsInside(Cell + Step))
	{
		Passages[GetGate(Cell, Step)] = true;
	}
}

int32 FMazeGrid::GetNumPassages(const FIntPoint& Cell) const
{
	int32 NumPassages = 0;
	for (const FIntPoint& Step : Steps)
	{
		NumPassages += IsPassage(Cell, Step) ? 1 : 0;
	}
	return NumPassages;
}

int32 FMazeGrid::GetLineLength(const FIntPoint& Cell, const FIntPoint& Step) const
{
	const FIntPoint Backwards(-Step.X, -Step.Y);
	int32 Length = 1;
	for (FIntPoint Current = Cell + Step; IsPassage(Current, Step); Current = Current + Step)
	{
		++Length;
	}
	for (FIntPoint Current = Cell; IsPassage(Current, Backwards); Current = Current + Backwards)
	{
		++Length;
	}
	return Length;
}

bool FMazeGrid::IsConnected() const
{
	return !GetDistances(FIntPoint::ZeroValue).Contains(-1);
}

void FMazeGrid::RemovePassage(int32 Gate)
{
	Passages[Gate] = false;
	if (!IsConnected())
	{
		Passages[Gate] = true;
	}
}

TArray<int32> FMazeGrid::GetShuffledGates(const FRandomStream& Random) const
{
	TArray<int32> Gates;
	for (int32 Gate = 0; Gate < GetNumGates(); ++Gate)
	{
		FIntPoint Cell;
		FIntPoint Step;
		GetGateSides(Gate, Cell, Step);
		if (IsInside(Cell + Step))
		{
			Gates.Insert(Gate, Random.RandHelper(Gates.Num() + 1));
		}
	}
	return Gates;
}

void FMazeGrid::DigWinding(const FRandomStream& Random, const FIntPoint& Start, int32 NumLoops, int32 MaxLine)
{
	// Almost always right the first time
	const int32 MaxTries = 40;
	for (int32 Try = 0; Try < MaxTries; ++Try)
	{
		Dig(Random, Start, 0);

		const TArray<int32> Gates = GetShuffledGates(Random);
		FIntPoint Cell;
		FIntPoint Step;

		// Opens everything that makes no long line, which gives a way around the long ones
		for (const int32 Gate : Gates)
		{
			GetGateSides(Gate, Cell, Step);
			if (!Passages[Gate] && GetLineLength(Cell, Step) <= MaxLine)
			{
				Passages[Gate] = true;
			}
		}

		bool bHasLongLine = false;
		for (const int32 Gate : Gates)
		{
			GetGateSides(Gate, Cell, Step);
			if (Passages[Gate] && GetLineLength(Cell, Step) > MaxLine)
			{
				RemovePassage(Gate);
				bHasLongLine |= Passages[Gate];
			}
		}

		// Back to a normal number of loops
		int32 NumPassages = 0;
		for (const bool bPassage : Passages)
		{
			NumPassages += bPassage ? 1 : 0;
		}
		for (const int32 Gate : Gates)
		{
			GetGateSides(Gate, Cell, Step);
			const bool bNeededByStart = (Cell == Start || Cell + Step == Start) && GetNumPassages(Start) <= 2;
			if (Passages[Gate] && !bNeededByStart && NumPassages > GetNumCells() - 1 + NumLoops)
			{
				RemovePassage(Gate);
				NumPassages -= Passages[Gate] ? 0 : 1;
			}
		}

		if (!bHasLongLine)
		{
			return;
		}
	}
}

void FMazeGrid::Dig(const FRandomStream& Random, const FIntPoint& Start, int32 NumLoops, const FIntPoint& ClosedCell)
{
	Passages.Init(false, GetNumGates());

	TArray<bool> Visited;
	Visited.Init(false, GetNumCells());
	Visited[GetIndex(Start)] = true;
	if (IsInside(ClosedCell))
	{
		Visited[GetIndex(ClosedCell)] = true;
	}

	// Goes back when it is stuck
	TArray<FIntPoint> Path;
	Path.Add(Start);
	while (!Path.IsEmpty())
	{
		const FIntPoint Cell = Path.Last();

		TArray<FIntPoint> Choices;
		for (const FIntPoint& Step : Steps)
		{
			if (IsInside(Cell + Step) && !Visited[GetIndex(Cell + Step)])
			{
				Choices.Add(Step);
			}
		}

		if (Choices.IsEmpty())
		{
			Path.Pop();
			continue;
		}

		const FIntPoint Step = Choices[Random.RandHelper(Choices.Num())];
		AddPassage(Cell, Step);
		Visited[GetIndex(Cell + Step)] = true;
		Path.Add(Cell + Step);
	}

	TArray<int32> Walls;
	for (int32 Gate = 0; Gate < GetNumGates(); ++Gate)
	{
		FIntPoint Cell;
		FIntPoint Step;
		GetGateSides(Gate, Cell, Step);
		if (IsInside(Cell + Step) && !Passages[Gate] && Cell != ClosedCell && Cell + Step != ClosedCell)
		{
			Walls.Add(Gate);
		}
	}
	for (int32 Index = 0; Index < NumLoops && !Walls.IsEmpty(); ++Index)
	{
		const int32 WallIndex = Random.RandHelper(Walls.Num());
		Passages[Walls[WallIndex]] = true;
		Walls.RemoveAt(WallIndex);
	}
}

TArray<int32> FMazeGrid::GetDistances(const FIntPoint& Start, TFunctionRef<bool(const FIntPoint&, const FIntPoint&)> CanPass) const
{
	TArray<int32> Distances;
	Distances.Init(-1, GetNumCells());
	if (!IsInside(Start))
	{
		return Distances;
	}
	Distances[GetIndex(Start)] = 0;

	TArray<FIntPoint> Queue;
	Queue.Add(Start);
	for (int32 Index = 0; Index < Queue.Num(); ++Index)
	{
		const FIntPoint Cell = Queue[Index];
		for (const FIntPoint& Step : Steps)
		{
			if (IsPassage(Cell, Step) && Distances[GetIndex(Cell + Step)] < 0 && CanPass(Cell, Step))
			{
				Distances[GetIndex(Cell + Step)] = Distances[GetIndex(Cell)] + 1;
				Queue.Add(Cell + Step);
			}
		}
	}
	return Distances;
}

TArray<int32> FMazeGrid::GetDistances(const FIntPoint& Start) const
{
	return GetDistances(Start, [](const FIntPoint&, const FIntPoint&) { return true; });
}
