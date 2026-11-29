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
    static string isThree(dynamic v)
    {
        return object.Equals(v, 3) ? "three" : "not three";
    }

    public static void run()
    {
        Console.WriteLine(isThree(3));
        Console.WriteLine(isThree(4));
        Console.WriteLine(isThree(new Point(1, 2)));
        Console.WriteLine(isThree("3"));
    }
}
