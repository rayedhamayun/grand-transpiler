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
        static int meet(dynamic thing, string who)
        {
            thing.greet(who);
            return thing.power * 10;
        }

        public static void run()
        {
            Console.WriteLine(meet(new Robot(), "cy"));
            Console.WriteLine(meet(new Parrot(), "di"));
        }
    }
