using System;

    class Counter
    {
        public int count = 0;
        public int step;

        public Counter(int step)
        {
            this.step = step;
        }

        public int tick()
        {
            count += step;
            return count;
        }
    }

    public class Prog
    {
        static dynamic make(int step)
        {
            return new Counter(step);
        }

        public static void run()
        {
            dynamic c = make(7);
            c.tick();
            Console.WriteLine(c.tick());
            Console.WriteLine(make(1).tick());
        }
    }
