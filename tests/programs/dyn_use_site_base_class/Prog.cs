using System;

    abstract class Animal
    {
        public string name;

        public Animal(string name)
        {
            this.name = name;
        }

        public abstract string sound();

        public string describe()
        {
            return name + " says " + sound();
        }
    }

    class Dog : Animal
    {
        public Dog() : base("dog")
        {
        }

        public override string sound()
        {
            return "woof";
        }
    }

    class Cat : Animal
    {
        public Cat() : base("cat")
        {
        }

        public override string sound()
        {
            return "meow";
        }
    }

    public class Prog
    {
        public static string introduce(dynamic animal)
        {
            return "this is " + animal.describe();
        }

        public static void run()
        {
            Console.WriteLine(new Dog().describe());
        }
    }
