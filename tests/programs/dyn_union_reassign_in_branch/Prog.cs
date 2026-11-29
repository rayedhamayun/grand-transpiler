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

public class Prog
{
    static string process(dynamic v)
    {
        if (v is Point)
        {
            int total = v.sum();
            v = "was point";
            return v + " " + total;
        }
        return "kept " + v;
    }

    public static void run()
    {
        Console.WriteLine(process(new Point(2, 8)));
        Console.WriteLine(process(4));
    }
}
