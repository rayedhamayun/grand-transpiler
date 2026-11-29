public class Prog {
    static Object best = null;

    static void offer(int score) {
        if (best == null || score > (Integer) best) {
            best = score;
        }
    }

    public static void run() {
        System.out.println(best == null ? "no best yet" : "has best");
        offer(4);
        offer(11);
        offer(7);
        System.out.println("best " + best);
        System.out.println((Integer) best * 2);
    }
}
