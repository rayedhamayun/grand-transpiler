using System;

class Size
{
    public int units;
    public string source;

    public Size(dynamic v)
    {
        if (v is int)
        {
            units = v;
            source = "number";
        }
        else
        {
            units = v.Length;
            source = "text '" + v + "'";
        }
    }
}

public class Prog
{
    public static void run()
    {
        Size a = new Size(7);
        Size b = new Size("abcd");
        Console.WriteLine(a.units + " from " + a.source);
        Console.WriteLine(b.units + " from " + b.source);
        Console.WriteLine(new Size(a.units + b.units).units);
    }
}
