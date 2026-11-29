using System;

class Stats
{
    public dynamic hits = 0;
    public dynamic label = "s";
}

public class Prog
{
    public static void run()
    {
        dynamic o = new Stats();
        o.hits++;
        o.hits++;
        o.hits += 5;
        o.hits--;
        o.label += o.hits;
        Console.WriteLine(o.hits);
        Console.WriteLine(o.label);
        Stats t = new Stats();
        t.hits = t.hits + 10;
        t.hits *= 3;
        Console.WriteLine(t.hits + o.hits);
    }
}
