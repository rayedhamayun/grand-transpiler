using System;

class Circle
{
    public int r;

    public Circle(int r)
    {
        this.r = r;
    }

    public int area()
    {
        return 3 * r * r;
    }

    public string name()
    {
        return "circle";
    }
}

class Square
{
    public int side;

    public Square(int side)
    {
        this.side = side;
    }

    public int area()
    {
        return side * side;
    }

    public string name()
    {
        return "square";
    }
}

class Triangle
{
    public int @base;
    public int height;

    public Triangle(int @base, int height)
    {
        this.@base = @base;
        this.height = height;
    }

    public int area()
    {
        return @base * height / 2;
    }

    public string name()
    {
        return "triangle";
    }
}

public class Prog
{
    static dynamic make(int i)
    {
        if (i % 3 == 0)
        {
            return new Circle(i + 1);
        }
        if (i % 3 == 1)
        {
            return new Square(i);
        }
        return new Triangle(i, 4);
    }

    public static void run()
    {
        for (int i = 0; i < 6; i++)
        {
            dynamic shape = make(i);
            Console.WriteLine(shape.name() + " " + shape.area());
        }
    }
}
