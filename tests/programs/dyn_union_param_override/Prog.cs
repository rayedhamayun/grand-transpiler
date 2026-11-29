using System;

class Handler
{
    public virtual string take(dynamic v)
    {
        return "base " + v;
    }
}

class Doubler : Handler
{
    public override string take(dynamic v)
    {
        if (v is int)
        {
            return "double " + (v * 2);
        }
        return base.take((object)v);
    }
}

public class Prog
{
    static void feed(Handler h, dynamic v)
    {
        Console.WriteLine(h.take(v));
    }

    public static void run()
    {
        Handler plain = new Handler();
        Handler twice = new Doubler();
        feed(plain, 4);
        feed(plain, "four");
        feed(twice, 4);
        feed(twice, "four");
    }
}
