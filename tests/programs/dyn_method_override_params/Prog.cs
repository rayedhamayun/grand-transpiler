using System;

class Scaler
{
    public virtual dynamic apply(dynamic value)
    {
        return value * 2;
    }
}

class Tripler : Scaler
{
    public override dynamic apply(dynamic value)
    {
        return value * 3;
    }
}

public class Prog
{
    static int run2(Scaler s, int v)
    {
        return s.apply(v);
    }

    public static void run()
    {
        Console.WriteLine(run2(new Scaler(), 5));
        Console.WriteLine(run2(new Tripler(), 5));
    }
}
