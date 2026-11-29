public class Prog {
    static int half(int n) {
        return n / 2;
    }

    static String shout(String s) {
        return s + "!";
    }

    public static void run() {
        int value = 40;
        String word = "hey";
        int typed = value;
        System.out.println(typed + 2);
        System.out.println(half(value));
        System.out.println(shout(word));
    }
}
