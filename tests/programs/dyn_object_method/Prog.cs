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
        public static void run()
        {
            dynamic c = new Counter(3);
            c.tick();
            c.tick();
            Console.WriteLine(c.tick());
        }
    }
