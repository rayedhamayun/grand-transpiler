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
        static dynamic current = null;

        static int tickCurrent()
        {
            if (current == null)
            {
                current = new Counter(5);
            }
            return current.tick();
        }

        public static void run()
        {
            Console.WriteLine(tickCurrent());
            Console.WriteLine(tickCurrent());
            current = null;
            Console.WriteLine(tickCurrent());
        }
    }
