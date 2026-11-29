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
            dynamic c = new Counter(2);
            c.count = 100;
            c.step = c.step * 5;
            c.tick();
            Console.WriteLine(c.count + " " + c.step);
        }
    }
