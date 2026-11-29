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
    public static void run()
    {
        dynamic v = new Point(1, 2);
        if (v is Point)
        {
            Console.WriteLine(v.sum());
            v = 10;
            Console.WriteLine(v + 1);
            v = "after";
            Console.WriteLine(v + "!");
        }
        v = new Point(5, 5);
        if (v is Point)
        {
            int s = v.sum();
            v = s * 2;
        }
        Console.WriteLine(v is int ? "doubled " + v : "unchanged");
    }
}
