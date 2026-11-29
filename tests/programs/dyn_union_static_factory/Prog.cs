using System;

class Sq
{
    public int side;

    public Sq(int side)
    {
        this.side = side;
    }

    public int area()
    {
        return side * side;
    }

    public string kind()
    {
        return "square";
    }
}

class Tri
{
    public int w;
    public int height;

    public Tri(int b, int height)
    {
        this.w = b;
        this.height = height;
    }

    public int area()
    {
        return w * height / 2;
    }

    public string kind()
    {
        return "triangle";
    }
}

class Shapes
{
    public static dynamic make(string kind, int n)
    {
        if (kind == "sq")
        {
            return new Sq(n);
        }
        return new Tri(n, n * 2);
    }
}

public class Prog
{
    public static void run()
    {
        dynamic a = Shapes.make("sq", 3);
        dynamic b = Shapes.make("tri", 4);
        Console.WriteLine(a.kind() + " " + a.area());
        Console.WriteLine(b.kind() + " " + b.area());
        Console.WriteLine(Shapes.make("sq", 2).area() + Shapes.make("tri", 2).area());
    }
}
