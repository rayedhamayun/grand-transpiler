using System;

class Point
{
    public int x;
    public int y;

    public Point(int x, int y)
    {
        this.x = x;
        this.y = y;
    }

    public int sum()
    {
        return x + y;
    }
}

class Board
{
    public int total = 0;

    public void add(int amount)
    {
        total = total + amount;
    }
}

public class Prog
{
    public static void run()
    {
        Board board = new Board();
        dynamic v = 4;
        if (v is int)
        {
            board.add(v);
        }
        v = new Point(3, 3);
        if (v is Point)
        {
            board.add(v.sum());
        }
        Console.WriteLine(board.total);
    }
}
