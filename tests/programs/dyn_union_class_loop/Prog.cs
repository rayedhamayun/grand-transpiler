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
        dynamic v = 0;
        int total = 0;
        for (int i = 0; i < 6; i++)
        {
            if (i % 3 == 0)
            {
                v = i;
            }
            else if (i % 3 == 1)
            {
                v = "s" + i;
            }
            else
            {
                v = new Point(i, i);
            }
            if (v is int)
            {
                total = total + v;
            }
            else if (v is Point)
            {
                total = total + v.sum();
            }
            else
            {
                Console.WriteLine("skip " + v);
            }
        }
        Console.WriteLine("total " + total);
    }
}
