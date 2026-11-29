public class Prog {
    static Object countdown(Object n, Object acc) {
        if ((Integer) n == 0) {
            return acc + "go";
        }
        return countdown((Integer) n - 1, acc + "" + n + " ");
    }

    public static void run() {
        System.out.println(countdown(3, ""));
        System.out.println(countdown(1, ">"));
    }
}
