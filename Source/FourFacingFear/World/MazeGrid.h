// Four Facing Fear

#pragma once

#include "CoreMinimal.h"

struct FRandomStream;

/**
 *  Square cells linked by passages. Two machines that dig with the same seed get the same maze.
 *  A gate is the number of a passage, open or not.
 */
class FMazeGrid
{
public:

	/** The four ways out of a cell */
	static const FIntPoint Steps[4];

	FMazeGrid(int32 SizeX, int32 SizeY);

	/** Every cell can be reached, except the closed one if there is one. The loops are the passages added on top of that */
	void Dig(const FRandomStream& Random, const FIntPoint& Start, int32 NumLoops, const FIntPoint& ClosedCell = FIntPoint::NoneValue);

	/** Same thing, without any straight line of more passages than MaxLine */
	void DigWinding(const FRandomStream& Random, const FIntPoint& Start, int32 NumLoops, int32 MaxLine);

	const FIntPoint& GetSize() const { return Size; }
	int32 GetNumCells() const { return Size.X * Size.Y; }
	int32 GetNumGates() const { return GetNumCells() * 2; }
	int32 GetIndex(const FIntPoint& Cell) const { return Cell.Y * Size.X + Cell.X; }
	FIntPoint GetCell(int32 Index) const { return FIntPoint(Index % Size.X, Index / Size.X); }
	bool IsInside(const FIntPoint& Cell) const;

	bool IsPassage(const FIntPoint& Cell, const FIntPoint& Step) const;
	void AddPassage(const FIntPoint& Cell, const FIntPoint& Step);
	int32 GetNumPassages(const FIntPoint& Cell) const;

	int32 GetGate(const FIntPoint& Cell, const FIntPoint& Step) const;

	/** The gate is between this cell and the next one along the step */
	void GetGateSides(int32 Gate, FIntPoint& OutCell, FIntPoint& OutStep) const;

	/** Number of steps from a cell to all the others, or -1 */
	TArray<int32> GetDistances(const FIntPoint& Start, TFunctionRef<bool(const FIntPoint&, const FIntPoint&)> CanPass) const;
	TArray<int32> GetDistances(const FIntPoint& Start) const;

private:

	/** Number of passages in a row, counting this one even if it is closed */
	int32 GetLineLength(const FIntPoint& Cell, const FIntPoint& Step) const;

	/** True if every cell can be reached */
	bool IsConnected() const;

	/** Closes a passage, unless some cells need it */
	void RemovePassage(int32 Gate);

	/** Every wall or passage between two cells, in a random order */
	TArray<int32> GetShuffledGates(const FRandomStream& Random) const;

	FIntPoint Size;

	/** By gate */
	TArray<bool> Passages;
};
