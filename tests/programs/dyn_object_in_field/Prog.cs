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

    class Holder
    {
        public dynamic item;

        public Holder(dynamic item)
        {
            this.item = item;
        }

        public int use()
        {
            return item.tick();
        }
    }

    public class Prog
    {
        public static void run()
        {
            Holder h = new Holder(new Counter(6));
            h.use();
            Console.WriteLine(h.use());
            Console.WriteLine(h.item.count);
        }
    }
