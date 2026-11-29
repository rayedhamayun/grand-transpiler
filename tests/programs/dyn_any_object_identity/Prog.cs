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
    static string same(dynamic a, dynamic b)
    {
        return a == b ? "same" : "different";
    }

    public static void run()
    {
        dynamic a = new Point(1, 2);
        dynamic b = a;
        dynamic c = new Point(1, 2);
        Console.WriteLine(same(a, b));
        Console.WriteLine(same(a, c));
        b.x = 10;
        Console.WriteLine(a.x + " " + c.x);
        Console.WriteLine(a != c ? "not c" : "c");
    }
}
