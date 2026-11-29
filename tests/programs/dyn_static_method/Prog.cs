using System;

class MathBox
{
    public static dynamic clamp(dynamic value, dynamic low, dynamic high)
    {
        if (value < low)
        {
            return low;
        }
        if (value > high)
        {
            return high;
        }
        return value;
    }
}

public class Prog
{
    public static void run()
    {
        Console.WriteLine(MathBox.clamp(15, 0, 10));
        Console.WriteLine(MathBox.clamp(-4, 0, 10));
        Console.WriteLine(MathBox.clamp(6, 0, 10));
    }
}
