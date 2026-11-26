using System;

class Shape
{
    public string name;
    public int sides;

    public Shape(string name, int sides)
    {
        this.name = name;
        this.sides = sides;
    }

    public string describe()
    {
        return name + " with " + sides + " sides";
    }
}

public class Prog
{
    static dynamic total = 0;

    static void add(dynamic amount)
    {
        total += amount;
    }

    static dynamic scale(dynamic value, dynamic factor)
    {
        return value * factor;
    }

    static dynamic greet(dynamic who)
    {
        return "hello " + who;
    }

    public static void run()
    {
        dynamic count = 3;
        count = count + 4;
        Console.WriteLine(count);
        Console.WriteLine(scale(count, 2));
        Console.WriteLine(greet("grand"));

        for (dynamic i = 0; i < 3; i++)
        {
            add(i * 10);
        }
        Console.WriteLine("total " + total);

        dynamic shape = new Shape("triangle", 3);
        Console.WriteLine(shape.describe());
        shape.sides = shape.sides + 1;
        Console.WriteLine(shape.sides);
        Console.WriteLine(shape.name + "!");

        dynamic word = "abc";
        word = word + count;
        Console.WriteLine(word);
        if (count > 5 && word != "abc")
        {
            Console.WriteLine("both changed");
        }
        int n = count;
        Console.WriteLine(n - 1);
    }
}
