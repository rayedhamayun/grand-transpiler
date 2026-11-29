using System;

class Robot
{
    public string charge()
    {
        return "charged";
    }

    public string name()
    {
        return "robot";
    }
}

class Parrot
{
    public string name()
    {
        return "parrot";
    }
}

public class Prog
{
    static string service(dynamic thing)
    {
        if (thing is Robot)
        {
            return thing.name() + " " + thing.charge();
        }
        return thing.name() + " fed";
    }

    public static void run()
    {
        Console.WriteLine(service(new Robot()));
        Console.WriteLine(service(new Parrot()));
    }
}
