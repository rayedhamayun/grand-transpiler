using System;

    class Robot
    {
        public int power = 3;

        public string name()
        {
            return "robot";
        }

        public void greet(string who)
        {
            Console.WriteLine("beep " + who);
        }
    }

    class Parrot
    {
        public int power = 1;

        public string name()
        {
            return "parrot";
        }

        public void greet(string who)
        {
            Console.WriteLine("hello " + who);
        }
    }

    public class Prog
    {
        public static void run()
        {
            dynamic thing = new Robot();
            Console.WriteLine(thing.name() + " " + thing.power);
            thing.greet("ann");
            thing = new Parrot();
            Console.WriteLine(thing.name() + " " + thing.power);
            thing.greet("bob");
        }
    }
