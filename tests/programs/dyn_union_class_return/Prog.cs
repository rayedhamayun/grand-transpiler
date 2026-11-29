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
    static dynamic make(int kind)
    {
        if (kind == 0)
        {
            return new Point(1, 2);
        }
        if (kind == 1)
        {
            return "label";
        }
        return kind * 100;
    }

    public static void run()
    {
        for (int k = 0; k < 3; k++)
        {
            dynamic made = make(k);
            if (made is Point)
            {
                Console.WriteLine("point at " + made.x + "," + made.y);
            }
            else if (made is string)
            {
                Console.WriteLine("string " + made);
            }
            else
            {
                Console.WriteLine("number " + (made + 1));
            }
        }
    }
}
