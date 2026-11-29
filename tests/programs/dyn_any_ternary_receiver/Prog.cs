using System;

class Robot
{
    public int id;

    public Robot(int id)
    {
        this.id = id;
    }

    public string name()
    {
        return "robot-" + id;
    }
}

class Person
{
    public string first;

    public Person(string first)
    {
        this.first = first;
    }

    public string name()
    {
        return first;
    }
}

public class Prog
{
    static string greet(bool useRobot, int n)
    {
        dynamic who = useRobot ? (dynamic)new Robot(n) : new Person("ann");
        return "hello " + who.name();
    }

    public static void run()
    {
        Console.WriteLine(greet(true, 7));
        Console.WriteLine(greet(false, 7));
        for (int i = 0; i < 3; i++)
        {
            Console.WriteLine(greet(i % 2 == 0, i));
        }
    }
}
