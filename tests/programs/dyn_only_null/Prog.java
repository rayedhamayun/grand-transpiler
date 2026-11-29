public class Prog {
    public static void run() {
        Object nothing = null;
        if (nothing == null) {
            System.out.println("it is null");
        }
        Object alias = nothing;
        System.out.println(alias == null ? "still null" : "changed");
    }
}
