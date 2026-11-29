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
        for (int i = 0; i < 3; i++)
        {
            dynamic v = i == 1 ? (dynamic)new Point(i, 10) : (dynamic)(i * 7);
            if (v is Point)
            {
                Console.WriteLine("point " + v.sum());
            }
            else
            {
                Console.WriteLine("number " + v);
            }
        }
    }
}
