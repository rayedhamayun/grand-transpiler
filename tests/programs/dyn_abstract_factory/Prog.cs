using System;

abstract class Shape
{
    public abstract int area();

    public string report()
    {
        return "area " + area();
    }
}

class Rect : Shape
{
    public int w;
    public int h;

    public Rect(int w, int h)
    {
        this.w = w;
        this.h = h;
    }

    public override int area()
    {
        return w * h;
    }
}

class Dot : Shape
{
    public Dot()
    {
    }

    public override int area()
    {
        return 0;
    }
}

public class Prog
{
    static dynamic create(string kind)
    {
        if (kind == "rect")
        {
            return new Rect(3, 4);
        }
        return new Dot();
    }

    public static void run()
    {
        dynamic a = create("rect");
        dynamic b = create("dot");
        Console.WriteLine(a.report());
        Console.WriteLine(b.report());
        Console.WriteLine(a.area() + b.area());
    }
}
