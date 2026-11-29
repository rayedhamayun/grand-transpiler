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

class Slot
{
    public dynamic held;

    public Slot(dynamic held)
    {
        this.held = held;
    }

    public int weight()
    {
        dynamic v = held;
        if (v is int)
        {
            return v * 10;
        }
        if (v is string)
        {
            return v.Length;
        }
        return v.sum();
    }
}

public class Prog
{
    static dynamic next(dynamic v)
    {
        if (v is int)
        {
            return v > 2 ? (dynamic)"big" : v + 1;
        }
        if (v is string)
        {
            return new Point(v.Length, 1);
        }
        return v.x;
    }

    public static void run()
    {
        dynamic v = 1;
        string trail = "";
        for (int i = 0; i < 6; i++)
        {
            Slot s = new Slot(v);
            trail = trail + s.weight() + " ";
            v = next(v);
        }
        Console.WriteLine(trail);
    }
}
