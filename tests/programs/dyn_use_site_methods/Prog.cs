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
        public static string report(dynamic counter)
        {
            return "at " + counter.count + " stepping " + counter.step;
        }

        public static void run()
        {
            Console.WriteLine("report is only called by other code");
        }
    }
